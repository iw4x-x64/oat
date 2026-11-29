#include "XModelSurfsIW4.h"

#include <cassert>
#include <cstdint>

using namespace IW4;

XModelSurfsLoader::XModelSurfsLoader(Zone& zone, ZoneInputStream& stream)
    : ContentLoaderBase(zone, stream),
      m_actions(zone)
{
}

void XModelSurfsLoader::Load(XModelSurfs** pAsset)
{
    assert(pAsset != nullptr);

    m_stream.PushBlock(XFILE_BLOCK_TEMP);

    if (*pAsset != nullptr)
    {
        const auto zonePtrType = GetZonePointerType(*pAsset);
        if (zonePtrType == ZonePointerType::FOLLOWING || zonePtrType == ZonePointerType::INSERT)
        {
            varXModelSurfs = m_stream.AllocOutOfBlock<XModelSurfs>(4);

            uintptr_t toInsertLookupEntry = 0;
            if (zonePtrType == ZonePointerType::INSERT)
                toInsertLookupEntry = m_stream.InsertPointerAliasLookup();

            FillStruct_XModelSurfs(m_actions.LoadXModelSurfsLayout(m_stream, 1uz));
            Load_XModelSurfs();

            auto* modelSurfs = m_zone.Memory().Alloc<XModelSurfs>();
            *modelSurfs = *varXModelSurfs;
            *pAsset = modelSurfs;

            if (zonePtrType == ZonePointerType::INSERT)
                m_stream.SetInsertedPointerAliasLookup(toInsertLookupEntry, modelSurfs);
        }
        else
        {
            *pAsset = m_stream.ConvertOffsetToAliasLookup(*pAsset);
        }
    }

    m_stream.PopBlock();
}

void XModelSurfsLoader::FillStruct_XModelSurfs(const ZoneStreamFillReadAccessor& fillAccessor)
{
    m_stream.AddPointerLookup(varXModelSurfs, fillAccessor.BlockBuffer(0));

    fillAccessor.FillPtr(varXModelSurfs->name, 0);
    fillAccessor.FillPtr(varXModelSurfs->surfs, 4);
    fillAccessor.Fill(varXModelSurfs->numsurfs, 8);
    fillAccessor.FillArray(varXModelSurfs->partBits, 12);
}

void XModelSurfsLoader::FillStruct_XSurface(const ZoneStreamFillReadAccessor& fillAccessor)
{
    fillAccessor.Fill(varXSurface->zoneHandle, 6);
    varXSurfaceVertexInfo = &varXSurface->vertInfo;
    FillStruct_XSurfaceVertexInfo(fillAccessor.AtOffset(16));
    fillAccessor.FillPtr(varXSurface->verts0, 28);
    m_stream.AddPointerLookup(&varXSurface->verts0, fillAccessor.BlockBuffer(28));
    fillAccessor.FillPtr(varXSurface->vertList, 36);
    m_stream.AddPointerLookup(&varXSurface->vertList, fillAccessor.BlockBuffer(36));
    fillAccessor.FillPtr(varXSurface->triIndices, 12);
    m_stream.AddPointerLookup(&varXSurface->triIndices, fillAccessor.BlockBuffer(12));
    fillAccessor.Fill(varXSurface->tileMode, 0);
    fillAccessor.Fill(varXSurface->deformed, 1);
    fillAccessor.Fill(varXSurface->vertCount, 2);
    fillAccessor.Fill(varXSurface->triCount, 4);
    fillAccessor.Fill(varXSurface->baseTriIndex, 8);
    fillAccessor.Fill(varXSurface->baseVertIndex, 10);
    fillAccessor.Fill(varXSurface->vertListCount, 32);
    fillAccessor.FillArray(varXSurface->partBits, 40);
}

void XModelSurfsLoader::FillStruct_XSurfaceVertexInfo(const ZoneStreamFillReadAccessor& fillAccessor)
{
    fillAccessor.FillArray(varXSurfaceVertexInfo->vertCount, 0);
    fillAccessor.FillPtr(varXSurfaceVertexInfo->vertsBlend, 8);
    m_stream.AddPointerLookup(&varXSurfaceVertexInfo->vertsBlend, fillAccessor.BlockBuffer(8));
}

void XModelSurfsLoader::FillStruct_XRigidVertList(const ZoneStreamFillReadAccessor& fillAccessor)
{
    m_stream.AddPointerLookup(varXRigidVertList, fillAccessor.BlockBuffer(0));

    fillAccessor.Fill(varXRigidVertList->boneOffset, 0);
    fillAccessor.Fill(varXRigidVertList->vertCount, 2);
    fillAccessor.Fill(varXRigidVertList->triOffset, 4);
    fillAccessor.Fill(varXRigidVertList->triCount, 6);
    fillAccessor.FillPtr(varXRigidVertList->collisionTree, 8);
    m_stream.AddPointerLookup(&varXRigidVertList->collisionTree, fillAccessor.BlockBuffer(8));
}

void XModelSurfsLoader::FillStruct_XSurfaceCollisionTree(const ZoneStreamFillReadAccessor& fillAccessor)
{
    m_stream.AddPointerLookup(varXSurfaceCollisionTree, fillAccessor.BlockBuffer(0));

    fillAccessor.Fill(varXSurfaceCollisionTree->trans, 0);
    fillAccessor.Fill(varXSurfaceCollisionTree->scale, 12);
    fillAccessor.Fill(varXSurfaceCollisionTree->nodeCount, 24);
    fillAccessor.FillPtr(varXSurfaceCollisionTree->nodes, 28);
    fillAccessor.Fill(varXSurfaceCollisionTree->leafCount, 32);
    fillAccessor.FillPtr(varXSurfaceCollisionTree->leafs, 36);
}

void XModelSurfsLoader::LoadArray_XSurface(const size_t count)
{
    assert(varXSurface != nullptr);

    auto* const arrayStart = varXSurface;

    const auto arrayFill = m_actions.LoadXSurfaceLayout(m_stream, count);
    for (size_t index = 0; index < count; index++)
    {
        varXSurface = arrayStart + index;
        FillStruct_XSurface(arrayFill.AtOffset(64 * index));
    }

    for (size_t index = 0; index < count; index++)
    {
        varXSurface = arrayStart + index;
        Load_XSurface();
    }
}

void XModelSurfsLoader::LoadArray_XRigidVertList(const size_t count)
{
    assert(varXRigidVertList != nullptr);

    auto* const arrayStart = varXRigidVertList;

    const auto arrayFill = m_stream.LoadWithFill(12 * count);
    for (size_t index = 0; index < count; index++)
    {
        varXRigidVertList = arrayStart + index;
        FillStruct_XRigidVertList(arrayFill.AtOffset(12 * index));
    }

    for (size_t index = 0; index < count; index++)
    {
        varXRigidVertList = arrayStart + index;
        Load_XRigidVertList();
    }
}

void XModelSurfsLoader::Load_XModelSurfs()
{
    assert(varXModelSurfs != nullptr);

    m_stream.PushBlock(XFILE_BLOCK_VIRTUAL);

    varXString = &varXModelSurfs->name;
    LoadXString(false);

    if (varXModelSurfs->surfs)
    {
        varXModelSurfs->surfs = m_stream.AllocOutOfBlock<XSurface>(4, varXModelSurfs->numsurfs);
        varXSurface = varXModelSurfs->surfs;
        LoadArray_XSurface(varXModelSurfs->numsurfs);
    }

    m_stream.PopBlock();
}

void XModelSurfsLoader::Load_XSurface()
{
    assert(varXSurface != nullptr);

    varXSurfaceVertexInfo = &varXSurface->vertInfo;
    Load_XSurfaceVertexInfo();

    m_stream.PushBlock(XFILE_BLOCK_VERTEX);
    if (varXSurface->verts0)
    {
        if (GetZonePointerType(varXSurface->verts0) == ZonePointerType::FOLLOWING)
        {
            varXSurface->verts0 = m_stream.Alloc<GfxPackedVertex>(16);
            m_stream.Load<GfxPackedVertex>(varXSurface->verts0, varXSurface->vertCount);
        }
        else
        {
            varXSurface->verts0 = m_stream.ConvertOffsetToPointerNative(varXSurface->verts0);
        }
    }
    m_stream.PopBlock();

    if (varXSurface->vertList)
    {
        if (GetZonePointerType(varXSurface->vertList) == ZonePointerType::FOLLOWING)
        {
            varXSurface->vertList = m_stream.AllocOutOfBlock<XRigidVertList>(4, varXSurface->vertListCount);
            varXRigidVertList = varXSurface->vertList;
            LoadArray_XRigidVertList(varXSurface->vertListCount);
        }
        else
        {
            varXSurface->vertList = m_stream.ConvertOffsetToPointerLookup(varXSurface->vertList).Expect();
        }
    }

    m_stream.PushBlock(XFILE_BLOCK_INDEX);
    if (varXSurface->triIndices)
    {
        if (GetZonePointerType(varXSurface->triIndices) == ZonePointerType::FOLLOWING)
        {
            varXSurface->triIndices = m_stream.Alloc<XSurfaceTri16>(16);
            m_stream.Load<XSurfaceTri16>(varXSurface->triIndices, varXSurface->triCount);
        }
        else
        {
            varXSurface->triIndices = m_stream.ConvertOffsetToPointerNative(varXSurface->triIndices);
        }
    }
    m_stream.PopBlock();
}

void XModelSurfsLoader::Load_XSurfaceVertexInfo()
{
    assert(varXSurfaceVertexInfo != nullptr);

    if (!varXSurfaceVertexInfo->vertsBlend)
        return;

    if (GetZonePointerType(varXSurfaceVertexInfo->vertsBlend) == ZonePointerType::FOLLOWING)
    {
        const auto* const vertCount = varXSurfaceVertexInfo->vertCount;

        varXSurfaceVertexInfo->vertsBlend = m_stream.Alloc<std::uint16_t>(2);
        m_stream.Load<std::uint16_t>(varXSurfaceVertexInfo->vertsBlend, vertCount[0] + 3 * vertCount[1] + 5 * vertCount[2] + 7 * vertCount[3]);
    }
    else
    {
        varXSurfaceVertexInfo->vertsBlend = m_stream.ConvertOffsetToPointerNative(varXSurfaceVertexInfo->vertsBlend);
    }
}

void XModelSurfsLoader::Load_XRigidVertList()
{
    assert(varXRigidVertList != nullptr);

    if (!varXRigidVertList->collisionTree)
        return;

    if (GetZonePointerType(varXRigidVertList->collisionTree) == ZonePointerType::FOLLOWING)
    {
        varXRigidVertList->collisionTree = m_stream.AllocOutOfBlock<XSurfaceCollisionTree>(4);
        varXSurfaceCollisionTree = varXRigidVertList->collisionTree;
        FillStruct_XSurfaceCollisionTree(m_stream.LoadWithFill(40));
        Load_XSurfaceCollisionTree();
    }
    else
    {
        varXRigidVertList->collisionTree = m_stream.ConvertOffsetToPointerLookup(varXRigidVertList->collisionTree).Expect();
    }
}

void XModelSurfsLoader::Load_XSurfaceCollisionTree()
{
    assert(varXSurfaceCollisionTree != nullptr);

    if (varXSurfaceCollisionTree->nodes)
    {
        varXSurfaceCollisionTree->nodes = m_stream.Alloc<XSurfaceCollisionNode>(16);
        m_stream.Load<XSurfaceCollisionNode>(varXSurfaceCollisionTree->nodes, varXSurfaceCollisionTree->nodeCount);
    }

    if (varXSurfaceCollisionTree->leafs)
    {
        varXSurfaceCollisionTree->leafs = m_stream.Alloc<XSurfaceCollisionLeaf>(2);
        m_stream.Load<XSurfaceCollisionLeaf>(varXSurfaceCollisionTree->leafs, varXSurfaceCollisionTree->leafCount);
    }
}
