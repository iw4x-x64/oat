#include "ImageIwdPostProcessor.h"

#include "Image/ImageCommon.h"
#include "Iwd/IwdCreator.h"

#include <algorithm>
#include <format>

namespace image
{
    AbstractIwdPostProcessor::AbstractIwdPostProcessor(const ZoneDefinitionContext& zoneDefinition,
                                                       ISearchPath& searchPath,
                                                       ZoneAssetCreationStateContainer& zoneStates,
                                                       IOutputPath& outDir)
        : m_zone_definition(zoneDefinition),
          m_search_path(searchPath),
          m_iwd_creator(zoneStates.GetZoneAssetCreationState<IwdCreator>()),
          m_out_dir(outDir),
          m_obj_container_index(0u),
          m_current_iwd(nullptr),
          m_current_iwd_start_index(0u),
          m_current_iwd_end_index(0u)
    {
        FindNextObjContainer();
    }

    bool AbstractIwdPostProcessor::AppliesToZoneDefinition(const ZoneDefinitionContext& zoneDefinition)
    {
        return std::ranges::any_of(zoneDefinition.m_zone_definition.m_obj_containers,
                                   [](const ZoneDefinitionObjContainer& objContainer)
                                   {
                                       return objContainer.m_type == ZoneDefinitionObjContainerType::IWD;
                                   });
    }

    void AbstractIwdPostProcessor::FindNextObjContainer()
    {
        const auto objContainerCount = m_zone_definition.m_zone_definition.m_obj_containers.size();
        while (m_obj_container_index < objContainerCount)
        {
            const auto& objContainer = m_zone_definition.m_zone_definition.m_obj_containers[m_obj_container_index++];

            if (objContainer.m_type != ZoneDefinitionObjContainerType::IWD)
                continue;

            m_current_iwd = m_iwd_creator.GetOrAddIwd(objContainer.m_name);
            m_current_iwd_start_index = objContainer.m_asset_start;
            m_current_iwd_end_index = objContainer.m_asset_end;
            return;
        }

        m_current_iwd = nullptr;
    }

    IwdToCreate* AbstractIwdPostProcessor::FindIwdListingAsset(const XAssetInfoGeneric& assetInfo) const
    {
        const auto& definition = m_zone_definition.m_zone_definition;
        const auto assetCount = static_cast<unsigned>(definition.m_assets.size());

        for (const auto& objContainer : definition.m_obj_containers)
        {
            if (objContainer.m_type != ZoneDefinitionObjContainerType::IWD)
                continue;

            for (auto i = objContainer.m_asset_start; i < objContainer.m_asset_end && i < assetCount; i++)
            {
                const auto& asset = definition.m_assets[i];
                if (!asset.m_is_reference && asset.m_asset_type == assetInfo.m_type && asset.m_asset_name == assetInfo.m_name)
                    return m_iwd_creator.GetOrAddIwd(objContainer.m_name);
            }
        }

        return nullptr;
    }

    void AbstractIwdPostProcessor::PostProcessAsset(XAssetInfoGeneric& assetInfo, AssetCreationContext& context)
    {
        if (assetInfo.m_name.empty() || assetInfo.m_name[0] == ',')
            return;

        while (m_current_iwd && m_zone_definition.m_asset_index_in_definition >= m_current_iwd_end_index)
            FindNextObjContainer();

        auto* iwd = m_current_iwd && m_zone_definition.m_asset_index_in_definition >= m_current_iwd_start_index ? m_current_iwd : FindIwdListingAsset(assetInfo);
        if (iwd)
        {
            iwd->AddFile(GetFileNameForAsset(assetInfo.m_name, ".iwi"));
            OnAssetAddedToIwd(assetInfo);
        }
    }

    void AbstractIwdPostProcessor::OnAssetAddedToIwd([[maybe_unused]] XAssetInfoGeneric& assetInfo) {}

    void AbstractIwdPostProcessor::FinalizeZone(AssetCreationContext& context)
    {
        m_iwd_creator.Finalize(m_search_path, m_out_dir);
    }
} // namespace image
