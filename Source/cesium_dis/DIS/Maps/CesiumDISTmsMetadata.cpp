#include "CesiumDISTmsMetadata.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "XmlFile.h"
#include "Internationalization/Regex.h"

bool ParseTmsMetadataFile(const FString& Path, FCesiumDISTmsMetadata& Out, FString& Error)
{
	Error.Reset();

	// 拒绝非本地路径
	if (Path.StartsWith(TEXT("http://")) || Path.StartsWith(TEXT("https://")))
	{
		Error = TEXT("不支持网络路径，仅接受本地文件");
		return false;
	}

	// 剥离 file:/// 协议前缀，转换为纯文件系统路径
	FString LocalPath = Path;
	if (LocalPath.StartsWith(TEXT("file:///")))
	{
		LocalPath = LocalPath.Mid(8); // 去掉 "file:///"
	}
	else if (LocalPath.StartsWith(TEXT("file://")))
	{
		LocalPath = LocalPath.Mid(7); // 去掉 "file://"
	}

	// 直接使用配置中的路径（已经是绝对路径）
	FString NormalizedPath = LocalPath;
	FPaths::NormalizeFilename(NormalizedPath);
	if (!FPaths::FileExists(NormalizedPath))
	{
		Error = FString::Printf(TEXT("文件不存在：%s"), *NormalizedPath);
		return false;
	}

	// 读取文件内容
	FString XmlContents;
	if (!FFileHelper::LoadFileToString(XmlContents, *NormalizedPath))
	{
		Error = FString::Printf(TEXT("无法读取文件：%s"), *NormalizedPath);
		return false;
	}

	// 剥离 XML 声明（<?xml ...?>），UE 的 FXmlFile 解析器可能不支持
	FString TrimmedContent = XmlContents.TrimStart();
	if (TrimmedContent.StartsWith(TEXT("<?xml")))
	{
		int32 DeclEnd = TrimmedContent.Find(TEXT("?>"));
		if (DeclEnd != INDEX_NONE)
		{
			XmlContents = TrimmedContent.Mid(DeclEnd + 2).TrimStart();
		}
	}

	// UE 的 FXmlFile 解析器不支持属性中 = 号周围的空格（如 version = "1.0.0"）
	// 用正则去掉 = 周围的空白
	static const FRegexPattern SpaceAroundEquals(TEXT("\\s*=\\s*"));
	FRegexMatcher Matcher(SpaceAroundEquals, XmlContents);
	FString FixedXml;
	int32 LastEnd = 0;
	while (Matcher.FindNext())
	{
		FixedXml += XmlContents.Mid(LastEnd, Matcher.GetMatchBeginning() - LastEnd);
		FixedXml += TEXT("=");
		LastEnd = Matcher.GetMatchEnding();
	}
	FixedXml += XmlContents.Mid(LastEnd);
	XmlContents = FixedXml;

	// 从缓冲区解析 XML
	FXmlFile XmlFile;
	if (!XmlFile.LoadFile(XmlContents, EConstructMethod::ConstructFromBuffer))
	{
		Error = FString::Printf(TEXT("XML 解析失败：%s | 内容前100字符: %s"),
			*XmlFile.GetLastError(), *XmlContents.Left(100));
		return false;
	}

	const FXmlNode* RootNode = XmlFile.GetRootNode();
	if (!RootNode || RootNode->GetTag() != TEXT("TileMap"))
	{
		Error = TEXT("根元素不是 TileMap");
		return false;
	}

	// 提取 Title
	const FXmlNode* TitleNode = RootNode->FindChildNode(TEXT("Title"));
	if (TitleNode)
	{
		Out.Title = TitleNode->GetContent().TrimStartAndEnd();
	}

	// 提取 BoundingBox
	const FXmlNode* BBoxNode = RootNode->FindChildNode(TEXT("BoundingBox"));
	if (!BBoxNode)
	{
		Error = TEXT("缺少 BoundingBox 元素");
		return false;
	}

	const FString& MinX = BBoxNode->GetAttribute(TEXT("minx"));
	const FString& MinY = BBoxNode->GetAttribute(TEXT("miny"));
	const FString& MaxX = BBoxNode->GetAttribute(TEXT("maxx"));
	const FString& MaxY = BBoxNode->GetAttribute(TEXT("maxy"));

	if (MinX.IsEmpty() || MinY.IsEmpty() || MaxX.IsEmpty() || MaxY.IsEmpty())
	{
		Error = TEXT("BoundingBox 缺少必要的属性（minx/miny/maxx/maxy）");
		return false;
	}

	Out.Coverage.West = FCString::Atod(*MinX);
	Out.Coverage.South = FCString::Atod(*MinY);
	Out.Coverage.East = FCString::Atod(*MaxX);
	Out.Coverage.North = FCString::Atod(*MaxY);

	// 检测 SRS，如果是 EPSG:3857（Web Mercator）则转换为 WGS84 经纬度
	const FXmlNode* SrsNode = RootNode->FindChildNode(TEXT("SRS"));
	if (SrsNode)
	{
		FString Srs = SrsNode->GetContent().TrimStartAndEnd().ToUpper();
		if (Srs.Contains(TEXT("3857")) || Srs.Contains(TEXT("900913")))
		{
			// Web Mercator → WGS84 转换
			auto MercatorXToLon = [](double X) { return X / 6378137.0 * (180.0 / PI); };
			auto MercatorYToLat = [](double Y)
			{
				double LatRad = 2.0 * FMath::Atan(FMath::Exp(Y / 6378137.0)) - PI / 2.0;
				return LatRad * (180.0 / PI);
			};

			Out.Coverage.West = MercatorXToLon(Out.Coverage.West);
			Out.Coverage.East = MercatorXToLon(Out.Coverage.East);
			Out.Coverage.South = MercatorYToLat(Out.Coverage.South);
			Out.Coverage.North = MercatorYToLat(Out.Coverage.North);
		}
	}

	// 验证边界
	if (!Out.Coverage.IsValid(Error))
	{
		return false;
	}

	// 提取 TileFormat
	const FXmlNode* TileFormatNode = RootNode->FindChildNode(TEXT("TileFormat"));
	if (TileFormatNode)
	{
		Out.TileWidth = FCString::Atoi(*TileFormatNode->GetAttribute(TEXT("width")));
		Out.TileHeight = FCString::Atoi(*TileFormatNode->GetAttribute(TEXT("height")));
		Out.MimeType = TileFormatNode->GetAttribute(TEXT("mime-type"));
	}

	// 提取 TileSets 并计算最大级别
	const FXmlNode* TileSetsNode = RootNode->FindChildNode(TEXT("TileSets"));
	if (!TileSetsNode)
	{
		Error = TEXT("缺少 TileSets 元素");
		return false;
	}

	int32 MaxLevel = INDEX_NONE;
	const TArray<FXmlNode*>& TileSetNodes = TileSetsNode->GetChildrenNodes();
	for (const FXmlNode* TileSetNode : TileSetNodes)
	{
		if (TileSetNode->GetTag() != TEXT("TileSet"))
		{
			continue;
		}
		const FString& OrderStr = TileSetNode->GetAttribute(TEXT("order"));
		if (OrderStr.IsEmpty())
		{
			Error = TEXT("TileSet 缺少 order 属性");
			return false;
		}
		const int32 Order = FCString::Atoi(*OrderStr);
		if (Order < 0)
		{
			Error = FString::Printf(TEXT("TileSet order 不能为负数：%d"), Order);
			return false;
		}
		MaxLevel = FMath::Max(MaxLevel, Order);
	}

	if (MaxLevel == INDEX_NONE)
	{
		Error = TEXT("TileSets 中没有有效的 TileSet");
		return false;
	}

	Out.MaximumLevel = MaxLevel;

	// 构建服务基础 URL：父目录转换为 file:/// 形式
	FString ParentDir = FPaths::GetPath(NormalizedPath);
	if (!ParentDir.EndsWith(TEXT("/")))
	{
		ParentDir += TEXT("/");
	}
	Out.ServiceBaseUrl = TEXT("file:///") + ParentDir;

	return true;
}
