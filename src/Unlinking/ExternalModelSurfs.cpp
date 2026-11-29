#include "ExternalModelSurfs.h"

#include "Game/IW4/IW4.h"
#include "Pool/XAssetInfo.h"
#include "Utils/Logging/Log.h"

#include <cstring>
#include <format>
#include <iterator>
#include <limits>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using namespace IW4;

namespace
{
    constexpr uint32_t CMODEL_VERSION = 1u;
    constexpr size_t CMODEL_HEADER_SIZE = 88u;
    constexpr size_t CMODEL_SECTION_HEADER_OFFSET = 8u;
    constexpr size_t CMODEL_SECTION_HEADER_SIZE = 20u;

    enum CModelSection : unsigned
    {
        SECTION_MAIN,
        SECTION_INDEX,
        SECTION_VERTEX,
        SECTION_FIXUP,

        SECTION_COUNT
    };

    constexpr unsigned DATA_SECTION_COUNT = SECTION_FIXUP;

    constexpr size_t SURFACE_SIZE = 84u;
    constexpr size_t RIGID_VERT_LIST_SIZE = 12u;
    constexpr size_t COLLISION_NODE_SIZE = 16u;
    constexpr size_t COLLISION_LEAF_SIZE = 2u;
    constexpr size_t VERTEX_SIZE = 32u;
    constexpr size_t TRIANGLE_SIZE = 6u;

    static_assert(sizeof(GfxPackedVertex) == VERTEX_SIZE);
    static_assert(sizeof(XSurfaceTri) == TRIANGLE_SIZE);
    static_assert(sizeof(XSurfaceCollisionNode) == COLLISION_NODE_SIZE);
    static_assert(sizeof(XSurfaceCollisionLeaf) == COLLISION_LEAF_SIZE);

    struct SurfaceCountOffsets
    {
        size_t m_vert_count;
        size_t m_tri_count;
        size_t m_zone_handle;
    };

    constexpr SurfaceCountOffsets SURFACE_COUNT_OFFSETS{2u, 4u, 6u};
    constexpr SurfaceCountOffsets SURFACE_COUNT_OFFSETS_ALPHA{4u, 6u, 3u};

    struct CModelPointer
    {
        unsigned m_section;
        size_t m_offset;
    };

    class CModelFile
    {
    public:
        explicit CModelFile(std::vector<uint8_t> data)
        {
            if (data.size() < CMODEL_HEADER_SIZE)
                throw std::runtime_error("file is shorter than its header");

            if (ReadFrom<uint32_t>(data, 0u) != CMODEL_VERSION)
                throw std::runtime_error(std::format("unsupported version {}", ReadFrom<uint32_t>(data, 0u)));

            int fixupStart[DATA_SECTION_COUNT];
            int fixupCount[DATA_SECTION_COUNT];
            std::vector<uint8_t> fixupSection;

            for (auto i = 0u; i < SECTION_COUNT; i++)
            {
                const auto header = CMODEL_SECTION_HEADER_OFFSET + i * CMODEL_SECTION_HEADER_SIZE;
                const auto size = ReadFrom<int32_t>(data, header);
                const auto offset = ReadFrom<int32_t>(data, header + 4u);

                if (size < 0 || offset < 0 || static_cast<size_t>(size) > data.size() || static_cast<size_t>(offset) > data.size() - static_cast<size_t>(size))
                    throw std::runtime_error(std::format("section {} lies outside the file", i));

                std::vector<uint8_t> section(data.begin() + offset, data.begin() + offset + size);

                if (i == SECTION_FIXUP)
                {
                    fixupSection = std::move(section);
                    continue;
                }

                m_sections[i] = std::move(section);
                fixupStart[i] = ReadFrom<int32_t>(data, header + 8u);
                fixupCount[i] = ReadFrom<int32_t>(data, header + 12u);
            }

            const auto fixupTotal = fixupSection.size() / sizeof(uint32_t);
            for (auto i = 0u; i < DATA_SECTION_COUNT; i++)
            {
                if (fixupStart[i] < 0 || fixupCount[i] < 0 || static_cast<size_t>(fixupStart[i]) > fixupTotal
                    || static_cast<size_t>(fixupCount[i]) > fixupTotal - static_cast<size_t>(fixupStart[i]))
                    throw std::runtime_error(std::format("section {} has fixups outside the fixup section", i));

                for (auto j = 0; j < fixupCount[i]; j++)
                {
                    const auto fixup = ReadFrom<uint32_t>(fixupSection, (static_cast<size_t>(fixupStart[i]) + j) * sizeof(uint32_t));
                    const auto target = fixup & 3u;
                    const auto offset = static_cast<size_t>(fixup >> 3u);

                    if (target >= DATA_SECTION_COUNT || offset > m_sections[i].size() || m_sections[i].size() - offset < sizeof(uint32_t))
                        throw std::runtime_error(std::format("section {} has an invalid fixup", i));

                    m_fixups[i][offset] = target;
                }
            }
        }

        template<typename T> [[nodiscard]] T Read(const unsigned section, const size_t offset) const
        {
            return ReadFrom<T>(m_sections[section], offset);
        }

        template<typename T> [[nodiscard]] T Read(const CModelPointer& pointer, const size_t offset) const
        {
            if (offset > std::numeric_limits<size_t>::max() - pointer.m_offset)
                throw std::runtime_error("data lies outside its section");

            return Read<T>(pointer.m_section, pointer.m_offset + offset);
        }

        [[nodiscard]] std::optional<CModelPointer> ReadPointer(const unsigned section, const size_t offset) const
        {
            const auto value = Read<uint32_t>(section, offset);
            const auto fixup = m_fixups[section].find(offset);

            if (fixup == m_fixups[section].end())
            {
                if (value != 0u)
                    throw std::runtime_error("pointer without a fixup");

                return std::nullopt;
            }

            return CModelPointer{fixup->second, value};
        }

        [[nodiscard]] std::optional<CModelPointer> ReadPointer(const CModelPointer& pointer, const size_t offset) const
        {
            return ReadPointer(pointer.m_section, pointer.m_offset + offset);
        }

        [[nodiscard]] size_t SectionSize(const unsigned section) const
        {
            return m_sections[section].size();
        }

        [[nodiscard]] const uint8_t* Data(const CModelPointer& pointer, const size_t size) const
        {
            const auto& section = m_sections[pointer.m_section];
            if (pointer.m_offset > section.size() || section.size() - pointer.m_offset < size)
                throw std::runtime_error("data lies outside its section");

            return section.data() + pointer.m_offset;
        }

    private:
        template<typename T> [[nodiscard]] static T ReadFrom(const std::vector<uint8_t>& buffer, const size_t offset)
        {
            if (offset > buffer.size() || buffer.size() - offset < sizeof(T))
                throw std::runtime_error("data lies outside its section");

            T value;
            std::memcpy(&value, buffer.data() + offset, sizeof(T));
            return value;
        }

        std::vector<uint8_t> m_sections[DATA_SECTION_COUNT];
        std::unordered_map<size_t, unsigned> m_fixups[DATA_SECTION_COUNT];
    };

    template<typename T> T* CopyArray(const CModelFile& file, const std::optional<CModelPointer>& pointer, const size_t count, ZoneMemory& memory)
    {
        if (count == 0u)
            return nullptr;

        if (!pointer)
            throw std::runtime_error("missing array");

        if (count > std::numeric_limits<size_t>::max() / sizeof(T))
            throw std::runtime_error("array is too large");

        auto* target = memory.Alloc<T>(count);
        std::memcpy(target, file.Data(*pointer, sizeof(T) * count), sizeof(T) * count);
        return target;
    }

    XSurfaceCollisionTree* LoadCollisionTree(const CModelFile& file, const CModelPointer& source, ZoneMemory& memory)
    {
        auto* tree = memory.Alloc<XSurfaceCollisionTree>();
        std::memset(tree, 0, sizeof(XSurfaceCollisionTree));

        static_assert(sizeof(tree->trans) == 12u && sizeof(tree->scale) == 12u);
        std::memcpy(&tree->trans, file.Data(source, 24u), sizeof(tree->trans));
        std::memcpy(&tree->scale, file.Data(source, 24u) + 12u, sizeof(tree->scale));

        tree->nodeCount = file.Read<uint32_t>(source, 24u);
        tree->nodes = CopyArray<XSurfaceCollisionNode>(file, file.ReadPointer(source, 28u), tree->nodeCount, memory);
        tree->leafCount = file.Read<uint32_t>(source, 32u);
        tree->leafs = CopyArray<XSurfaceCollisionLeaf>(file, file.ReadPointer(source, 36u), tree->leafCount, memory);

        return tree;
    }

    XRigidVertList* LoadVertLists(const CModelFile& file, const std::optional<CModelPointer>& source, const unsigned count, ZoneMemory& memory)
    {
        if (count == 0u)
            return nullptr;

        if (!source)
            throw std::runtime_error("missing vert list");

        auto* lists = memory.Alloc<XRigidVertList>(count);
        std::memset(lists, 0, sizeof(XRigidVertList) * count);

        for (auto i = 0u; i < count; i++)
        {
            const CModelPointer list{source->m_section, source->m_offset + i * RIGID_VERT_LIST_SIZE};

            lists[i].boneOffset = file.Read<uint16_t>(list, 0u);
            lists[i].vertCount = file.Read<uint16_t>(list, 2u);
            lists[i].triOffset = file.Read<uint16_t>(list, 4u);
            lists[i].triCount = file.Read<uint16_t>(list, 6u);

            if (const auto tree = file.ReadPointer(list, 8u))
                lists[i].collisionTree = LoadCollisionTree(file, *tree, memory);
        }

        return lists;
    }

    CModelPointer SurfaceAt(const CModelPointer& surfs, const unsigned index)
    {
        return {surfs.m_section, surfs.m_offset + index * SURFACE_SIZE};
    }

    const SurfaceCountOffsets& FindSurfaceCountOffsets(const CModelFile& file, const CModelPointer& surfs, const unsigned numsurfs)
    {
        for (const auto* offsets : {&SURFACE_COUNT_OFFSETS, &SURFACE_COUNT_OFFSETS_ALPHA})
        {
            auto vertCount = 0uz;
            auto triCount = 0uz;

            for (auto i = 0u; i < numsurfs; i++)
            {
                vertCount += file.Read<uint16_t>(SurfaceAt(surfs, i), offsets->m_vert_count);
                triCount += file.Read<uint16_t>(SurfaceAt(surfs, i), offsets->m_tri_count);
            }

            if (vertCount * VERTEX_SIZE == file.SectionSize(SECTION_VERTEX) && triCount * TRIANGLE_SIZE == file.SectionSize(SECTION_INDEX))
                return *offsets;
        }

        throw std::runtime_error("surface counts do not match the index and vertex sections");
    }

    void LoadSurface(const CModelFile& file, const CModelPointer& source, const SurfaceCountOffsets& offsets, XSurface& surface, ZoneMemory& memory)
    {
        std::memset(&surface, 0, sizeof(XSurface));

        surface.tileMode = file.Read<char>(source, 0u);
        surface.deformed = file.Read<uint8_t>(source, 1u) != 0u;
        surface.vertCount = file.Read<uint16_t>(source, offsets.m_vert_count);
        surface.triCount = file.Read<uint16_t>(source, offsets.m_tri_count);
        surface.zoneHandle = file.Read<char>(source, offsets.m_zone_handle);
        surface.baseTriIndex = file.Read<uint16_t>(source, 8u);
        surface.baseVertIndex = file.Read<uint16_t>(source, 12u);

        surface.triIndices = CopyArray<XSurfaceTri16>(file, file.ReadPointer(source, 16u), surface.triCount, memory);

        for (auto i = 0u; i < std::extent_v<decltype(surface.vertInfo.vertCount)>; i++)
            surface.vertInfo.vertCount[i] = file.Read<int16_t>(source, 20u + i * sizeof(int16_t));

        const auto& vertCount = surface.vertInfo.vertCount;
        const auto blendCount = static_cast<size_t>(vertCount[0]) + 3u * vertCount[1] + 5u * vertCount[2] + 7u * vertCount[3];
        surface.vertInfo.vertsBlend = CopyArray<uint16_t>(file, file.ReadPointer(source, 28u), blendCount, memory);

        surface.verts0 = CopyArray<GfxPackedVertex>(file, file.ReadPointer(source, 32u), surface.vertCount, memory);

        surface.vertListCount = file.Read<uint32_t>(source, 40u);
        surface.vertList = LoadVertLists(file, file.ReadPointer(source, 44u), surface.vertListCount, memory);

        for (auto i = 0u; i < std::extent_v<decltype(surface.partBits)>; i++)
            surface.partBits[i] = file.Read<int32_t>(source, 52u + i * sizeof(int32_t));
    }

    void LoadModelSurfs(const CModelFile& file, XModelSurfs& modelSurfs, ZoneMemory& memory)
    {
        const auto numsurfs = file.Read<uint16_t>(SECTION_MAIN, 8u);
        const auto surfs = file.ReadPointer(SECTION_MAIN, 4u);

        if (numsurfs > 0u && !surfs)
            throw std::runtime_error("missing surfaces");

        XSurface* surfaces = nullptr;
        if (numsurfs > 0u)
        {
            const auto& offsets = FindSurfaceCountOffsets(file, *surfs, numsurfs);

            surfaces = memory.Alloc<XSurface>(numsurfs);
            for (auto i = 0u; i < numsurfs; i++)
                LoadSurface(file, SurfaceAt(*surfs, i), offsets, surfaces[i], memory);
        }

        modelSurfs.surfs = surfaces;
        modelSurfs.numsurfs = numsurfs;

        for (auto i = 0u; i < std::extent_v<decltype(modelSurfs.partBits)>; i++)
            modelSurfs.partBits[i] = file.Read<int32_t>(SECTION_MAIN, 12u + i * sizeof(int32_t));
    }

    std::optional<std::vector<uint8_t>> ReadFile(ISearchPath& searchPath, const std::string& path)
    {
        const auto file = searchPath.Open(path);
        if (!file.IsOpen() || file.m_length < 0)
            return std::nullopt;

        std::vector<uint8_t> data(static_cast<size_t>(file.m_length));
        file.m_stream->read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));

        if (file.m_stream->gcount() != static_cast<std::streamsize>(data.size()))
            return std::nullopt;

        return data;
    }
} // namespace

namespace external_model_surfs
{
    bool Load(const Zone& zone, ISearchPath& searchPath)
    {
        if (zone.m_game_id != GameId::IW4)
            return true;

        auto& memory = zone.Memory();
        auto succeeded = true;
        auto loadedLods = 0u;
        auto loadedModels = 0u;

        for (const auto* asset : zone.m_pools)
        {
            if (asset->m_type != ASSET_TYPE_XMODEL)
                continue;

            auto* model = static_cast<XModel*>(asset->m_ptr);
            auto surfIndex = 0u;
            auto loadedAny = false;

            for (auto i = 0u; i < model->numLods && i < std::extent_v<decltype(model->lodInfo)>; i++)
            {
                auto& lod = model->lodInfo[i];
                auto* modelSurfs = lod.modelSurfs;

                if (modelSurfs && !modelSurfs->surfs && modelSurfs->name)
                {
                    const auto path = std::format("models/{}", modelSurfs->name);
                    const auto data = ReadFile(searchPath, path);

                    if (!data)
                    {
                        con::warn("Could not find \"{}\" for xmodel \"{}\"", path, model->name);
                        continue;
                    }

                    try
                    {
                        const CModelFile file(*data);
                        LoadModelSurfs(file, *modelSurfs, memory);
                    }
                    catch (const std::exception& e)
                    {
                        con::error("Could not load \"{}\" for xmodel \"{}\": {}", path, model->name, e.what());
                        succeeded = false;
                        continue;
                    }

                    lod.numsurfs = modelSurfs->numsurfs;
                    lod.surfIndex = static_cast<uint16_t>(surfIndex);
                    std::memcpy(lod.partBits, modelSurfs->partBits, sizeof(lod.partBits));

                    loadedLods++;
                    loadedAny = true;
                }

                surfIndex += lod.numsurfs;
            }

            if (loadedAny)
                loadedModels++;
        }

        if (loadedLods > 0u)
            con::info("Loaded external surfaces for {} lods of {} xmodels", loadedLods, loadedModels);

        return succeeded;
    }
} // namespace external_model_surfs
