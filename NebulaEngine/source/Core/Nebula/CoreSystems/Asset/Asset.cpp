#include "Asset.h"

#include "AssetManager.h"

namespace Nebula
{
    void Asset::OnZeroRefCount()
    {
        AssetManager::Get().NotifyAssetDeletion(this);
    }
}
