#pragma once

#include "Game/IW4/IW4.h"
#include "Game/IW4/XAssets/xmodel/xmodel_actions.h"
#include "Loading/ContentLoaderBase.h"

namespace IW4
{
    class XModelSurfsLoader final : public ContentLoaderBase
    {
    public:
        XModelSurfsLoader(Zone& zone, ZoneInputStream& stream);

        void Load(XModelSurfs** pAsset);

    private:
        void FillStruct_XModelSurfs(const ZoneStreamFillReadAccessor& fillAccessor);
        void FillStruct_XSurface(const ZoneStreamFillReadAccessor& fillAccessor);
        void FillStruct_XSurfaceVertexInfo(const ZoneStreamFillReadAccessor& fillAccessor);
        void FillStruct_XRigidVertList(const ZoneStreamFillReadAccessor& fillAccessor);
        void FillStruct_XSurfaceCollisionTree(const ZoneStreamFillReadAccessor& fillAccessor);
        void LoadArray_XSurface(size_t count);
        void LoadArray_XRigidVertList(size_t count);
        void Load_XModelSurfs();
        void Load_XSurface();
        void Load_XSurfaceVertexInfo();
        void Load_XRigidVertList();
        void Load_XSurfaceCollisionTree();

        Actions_XModel m_actions;
        XModelSurfs* varXModelSurfs = nullptr;
        XSurface* varXSurface = nullptr;
        XSurfaceVertexInfo* varXSurfaceVertexInfo = nullptr;
        XRigidVertList* varXRigidVertList = nullptr;
        XSurfaceCollisionTree* varXSurfaceCollisionTree = nullptr;
    };
} // namespace IW4
