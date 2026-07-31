#include "CesiumDISTmsMetadata.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "XmlFile.h"

bool ParseTmsMetadataFile(const FString& Path, FCesiumDISTmsMetadata& Out, FString& Error)
{
	Error.Reset();

	// 拒绝非本地路径
	if (Path.StartsWith(TEXT("http://")) || Path.StartsWith(TEXT("https://")))
	{
		Error = TEXT("不支持网络路径，仅接受本地文件");
		return false;
	}

	// 规范化路径
	FString NormalizedPath = FPaths::ConvertRelativePathToFull(Path);
	if (!FPaths::FileExists(NormalizedPath))
	{
		Error = FString::Printf(TEXT("文件不存在：%s"), *NormalizedPath);
		return false;
	}

	FString XmlContents;
	if (!FFileHelper::LoadFileToString(XmlContents, *NormalizedPath))
	{
		Error = FString::Printf(TEXT("无法读取 XML 文件：%s"), *NormalizedPath);
		return false;
	}

	// 通过字符串缓冲区解析，以统一本地文件的字符编码处理。
	FXmlFile XmlFile;
	if (!XmlFile.LoadFile(XmlContents, EConstructMethod::ConstructFromBuffer))
	{
		Error = FString::Printf(TEXT("XML 解析失败：%s"), *XmlFile.GetLastError());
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
