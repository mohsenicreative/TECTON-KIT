// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "designer.hpp"
#include "editor.hpp"
#include "gallery.hpp"
#include "handles.hpp"
#include "nitrous.hpp"
#include "resource.h"
#include "window.hpp"
#include <AssetManagement/AssetUser.h>
#include <MeshNormalSpec.h>
#include <QCoreApplication>
#include <QLabel>
#include <QThread>
#include <QVBoxLayout>
#include <algorithm>
#include <atomic>
#include <bitmap.h>
#include <cmath>
#include <cwchar>
#include <hold.h>
#include <iparamb2.h>
#include <iparamm2.h>
#include <limits>
#include <max.h>
#include <memory>
#include <modstack.h>
#include <notify.h>
#include <shape.h>
#include <splshape.h>
#include <stdmat.h>
#include <tectonkit/generators/conform.hpp>
#include <tectonkit/generators/execution.hpp>
#include <tectonkit/generators/inspection.hpp>
#include <tectonkit/generators/pattern.hpp>
#include <tectonkit/generators/viewport.hpp>
#include <triobj.h>
#include <units.h>
#include <unordered_set>

static_assert(MAX_VERSION_MAJOR == 29 && _ITERATOR_DEBUG_LEVEL == 0);
namespace {
HINSTANCE module;
const Class_ID patternClassId(1525034328, 472489234);
constexpr auto patternName = L"Tecton Pattern";
enum Field {
    width = 0,
    depth = 1,
    thickness = 2,
    gap = 3,
    stagger = 4,
    origin_u = 5,
    origin_v = 6,
    min_cut = 7,
    plane = 8,
    feedback = 9,
    pattern_id = 10,
    seed_id = 11,
    density_id = 12,
    variation_id = 13,
    rotation_id = 25,
    layerType = 26,
    layerOrder = 27,
    layerMuted = 28,
    layerSolo = 29,
    layerChance = 30,
    layerSeed = 31,
    layerWorld = 32,
    layerProjection = 33,
    layerLow = 34,
    layerHigh = 35,
    layerCurve = 36,
    layerInvert = 37,
    layerLevel = 38,
    layerSelection = 39,
    layerRadiusMM = 40,
    layerScale = 41,
    layerMoveMM = 42,
    layerTurn = 43,
    layerNode = 44,
    layerMap = 45,
    repeatCount = 46,
    repeatAxis = 47,
    repeatPhase = 48,
    repeatStepMM = 49,
    repeatExtraMM = 50,
    repeatOmit = 51,
    clipAfter = 52,
    motifData = 53,
    uvMode = 54,
    uvWidth = 55,
    uvHeight = 56,
    uvAngle = 57,
    uvOffset = 58,
    uvJitter = 59,
    surfaceSeed = 60,
    weightedIDs = 61,
    materialIDs = 62,
    materialWeights = 63,
    replaceIDs = 64,
    replaceUV = 65,
    edgeProfile,
    edgeWidthMM,
    edgeDepthMM,
    edgeSegments,
    edgeBottom,
    smoothEdges,
    explicitNormals,
    creaseAngle,
    normalBias,
    gapV,
    rowPercent,
    fitPanels,
    guideSlot,
    guideLines,
    overlapPairs,
    guideCacheHits,
    followSpline,
    pathHeight,
    pathDirection,
    pathAlign,
    pathShift,
    pathSeam,
    pathCorner,
    pathSize,
    pathTolerance,
    pathUnwrap,
    borderMM,
    revealMM,
    openingType,
    openingU,
    openingV,
    openingWidth,
    openingHeight,
    openingNode,
    viewportDraft,
    pathBend,
    pathSplit,
    pathSplitAngle,
    pathJoint,
    projectOn,
    projectNode,
    projectSelected,
    projectMode,
    projectAlign,
    projectSmooth,
    projectReach,
    projectOffset,
    projectSteps,
    projectFaces,
    projectIgnored,
    projectPlaced,
    projectMissed,
    projectDistant,
    projectMultiple,
    projectExact,
    projectAdaptive,
    projectTolerance,
    projectPreserve,
    projectGuides,
    projectReused,
    projectRefined,
    workerCount,
    panelCacheMB,
    viewportQuality,
    proxyLimit,
    pauseGeneration,
    usedWorkers,
    panelsBuilt,
    panelsReused,
    panelMemory,
    displayDetail,
    maximumPerformance,
    lodPixels,
    background,
    asyncState,
    wireCount,
    residentCount,
    drawCount,
    lodState,
    uploadCount,
    chunkCount,
    reusedCount,
    culledCount,
    instanceCount,
    spanCount,
    detailMemory,
    detailGroups,
    detailBufferInstances,
    detailUploads,
    detailMaps,
    detailBudget,
    stat_planUS,
    stat_wireUS,
    stat_detailUS,
    stat_viewUS,
    stat_streamHits,
    stat_streamWrites,
    stat_streamKB,
    stat_items,
    stat_packed,
    stat_materials,
    stat_generationUS,
    stat_conversionUS,
    profileGPU,
    stat_ticks,
    stat_samples,
    stat_meshKB,
    stat_vertices,
    stat_faces,
    stat_fieldReuse,
    stat_totalConversion,
    stat_pages,
    stat_sweeps,
    stat_autoRequests,
    stat_autoRedraws,
    stat_layerIssue,
    stat_overlapA,
    stat_overlapB,
    checkPanels,
    resolvePanels,
    clearanceMM,
    minVolume,
    selfCount,
    cornerSamples,
    cornerFallbacks,
    cornerError,
    backgroundChecks,
    checkPending,
    checkReuse,
    markedEdges,
    draftLines,
    draftDraws,
    layerSource,
    groupDraws
};

class PatternDialog final : public ParamMap2UserDlgProc {
  public:
    INT_PTR DlgProc(TimeValue, IParamMap2*, HWND, UINT, WPARAM, LPARAM) override;
    void DeleteThis() override {}
};
PatternDialog dialog;
class FeedbackAccessor final : public PBAccessor {
  public:
    void Set(PB2Value&, ReferenceMaker*, ParamID, int, TimeValue) override;
    void Get(PB2Value&, ReferenceMaker*, ParamID, int, TimeValue, Interval&) override;
};
FeedbackAccessor accessor;

class Descriptor final : public ClassDesc2 {
  public:
    int IsPublic() override { return TRUE; }
    void* Create(BOOL) override;
    const MCHAR* ClassName() override { return patternName; }
    const MCHAR* NonLocalizedClassName() override { return patternName; }
    const MCHAR* InternalName() override { return L"TectonPattern"; }
    SClass_ID SuperClassID() override { return OSM_CLASS_ID; }
    Class_ID ClassID() override { return patternClassId; }
    const MCHAR* Category() override { return L"TECTON KIT"; }
    HINSTANCE HInstance() override { return module; }
};
Descriptor descriptor;
// clang-format off
ParamBlockDesc2 params(0,L"layout",IDS_TITLE,&descriptor,
    P_AUTO_CONSTRUCT | P_AUTO_UI | P_VERSION | P_MULTIMAP,21,0,11,
    0,ID_PATH,IDS_PATH,0,0,&dialog,
    1,ID_PANEL,IDS_TITLE,0,0,&dialog,
    2,ID_LAYOUT,IDS_LAYOUT,0,APPENDROLL_CLOSED,&dialog,
    3,ID_DISTRIBUTION,IDS_DISTRIBUTION,0,APPENDROLL_CLOSED,&dialog,
    4,ID_CONFORM,IDS_CONFORM,0,APPENDROLL_CLOSED,&dialog,
    5,ID_OPENINGS,IDS_OPENINGS,0,APPENDROLL_CLOSED,&dialog,
    6,ID_EDGES,IDS_EDGES,0,APPENDROLL_CLOSED,&dialog,
    7,ID_SURFACE,IDS_SURFACE,0,APPENDROLL_CLOSED,&dialog,
    8,ID_DIAGNOSTICS,IDS_DIAGNOSTICS,0,APPENDROLL_CLOSED,&dialog,
    9,ID_PERF,IDS_PERF,0,APPENDROLL_CLOSED,&dialog,
    10,ID_OUTPUT,IDS_OUTPUT,0,APPENDROLL_CLOSED,&dialog,
    workerCount,L"workerCount",TYPE_INT,0,IDS_PERF,p_default,0,p_range,0,4096,p_ui,9,TYPE_SPINNER,EDITTYPE_INT,WORK_EDIT,WORK_SPIN,1.f,p_end,
    lodPixels,L"lodPixels",TYPE_INT,0,IDS_PERF,p_default,320,p_range,16,4096,p_ui,9,TYPE_SPINNER,EDITTYPE_INT,LOD_EDIT,LOD_SPIN,1.f,p_end,
    background,L"backgroundRefinement",TYPE_BOOL,0,IDS_PERF,p_default,TRUE,p_ui,9,TYPE_SINGLECHECKBOX,BG_CHECK,p_end,
    asyncState,L"refinementState",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    wireCount,L"previewSegments",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    residentCount,L"uploadedSegments",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    lodState,L"previewLOD",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    uploadCount,L"previewUploads",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    chunkCount,L"previewChunks",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    reusedCount,L"previewReusedChunks",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    culledCount,L"previewCulledChunks",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    spanCount,L"previewPixelSpan",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailMemory,L"detailCacheKB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailGroups,L"detailPrototypes",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailBufferInstances,L"detailBufferInstances",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailUploads,L"detailUploads",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailMaps,L"detailUVMask",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_planUS,L"previewPlanUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_wireUS,L"previewWireUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_detailUS,L"previewDetailUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_viewUS,L"previewViewUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_streamHits,L"detailStreamHits",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_streamWrites,L"detailStreamWrites",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_streamKB,L"detailStreamKB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_items,L"previewItems",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_packed,L"detailPackedPanels",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_materials,L"detailMaterials",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_meshKB,L"meshCacheKB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_vertices,L"reusedVertices",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_sweeps,L"sweptPanelsReused",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_pages,L"assemblyPagesReused",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_fieldReuse,L"fieldSamplesReused",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_overlapA,L"chartOverlapFaceA",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    cornerSamples,L"cornerSamples",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    cornerFallbacks,L"cornerFallbacks",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    cornerError,L"maxCornerErrorMM",TYPE_FLOAT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    selfCount,L"selfIntersectingPanels",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    stat_overlapB,L"chartOverlapFaceB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    stat_layerIssue,L"lastLayerIssue",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    stat_autoRequests,L"autoRefineRequests",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_autoRedraws,L"autoRefineRedraws",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_totalConversion,L"totalConversionKB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_faces,L"reusedFaces",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_generationUS,L"generationUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    profileGPU,L"profileGPU",TYPE_BOOL,0,IDS_PERF,p_default,FALSE,p_ui,9,TYPE_SINGLECHECKBOX,PROFILE_GPU,p_end,
    stat_ticks,L"wireGPUTicks",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_samples,L"wireGPUSamples",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    stat_conversionUS,L"conversionUS",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    detailBudget,L"detailCacheMB",TYPE_INT,0,IDS_PERF,p_default,32,p_range,0,256,p_ui,9,TYPE_SPINNER,EDITTYPE_INT,DETAIL_EDIT,DETAIL_SPIN,1.f,p_end,
    instanceCount,L"previewInstances",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    drawCount,L"previewDraws",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    maximumPerformance,L"maximumPerformance",TYPE_BOOL,P_TRANSIENT|P_RESET_DEFAULT,IDS_PERF,p_accessor,&accessor,p_ui,9,TYPE_SINGLECHECKBOX,PERF_MAX,p_end,
    panelCacheMB,L"panelCacheMB",TYPE_INT,0,IDS_PERF,p_default,16,p_range,0,128,p_ui,9,TYPE_SPINNER,EDITTYPE_INT,CACHE_EDIT,CACHE_SPIN,1.f,p_end,
    viewportQuality,L"viewportQuality",TYPE_INT,0,IDS_PERF,p_default,0,p_range,0,4,p_ui,9,TYPE_RADIO,5,VIEW_FULL,VIEW_AUTO,VIEW_BOX,VIEW_PROGRESS,VIEW_NITROUS,p_vals,0,1,2,3,4,p_end,
    proxyLimit,L"proxyLimit",TYPE_INT,0,IDS_PERF,p_default,1000,p_range,1,20000,p_ui,9,TYPE_SPINNER,EDITTYPE_INT,PROXY_EDIT,PROXY_SPIN,1.f,p_end,
    pauseGeneration,L"pauseGeneration",TYPE_BOOL,0,IDS_PERF,p_default,FALSE,p_ui,9,TYPE_SINGLECHECKBOX,PERF_PAUSE,p_end,
    usedWorkers,L"lastWorkerCount",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    panelsBuilt,L"panelsBuilt",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    panelsReused,L"panelsReused",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    panelMemory,L"panelCacheKB",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    displayDetail,L"lastPreviewDetail",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_PERF,p_accessor,&accessor,p_end,
    width,L"widthMM",TYPE_FLOAT,P_ANIMATABLE,IDS_WIDTH,
        p_default,600.0f,p_range,1.0f,10000.0f,
        p_ui,1,TYPE_SPINNER,EDITTYPE_FLOAT,WIDTH_EDIT,WIDTH_SPIN,SPIN_AUTOSCALE,p_end,
    depth,L"depthMM",TYPE_FLOAT,P_ANIMATABLE,IDS_DEPTH,
        p_default,300.0f,p_range,1.0f,10000.0f,
        p_ui,1,TYPE_SPINNER,EDITTYPE_FLOAT,DEPTH_EDIT,DEPTH_SPIN,SPIN_AUTOSCALE,p_end,
    thickness,L"thicknessMM",TYPE_FLOAT,P_ANIMATABLE,IDS_THICK,
        p_default,20.0f,p_range,1.0f,10000.0f,
        p_ui,1,TYPE_SPINNER,EDITTYPE_FLOAT,THICK_EDIT,THICK_SPIN,SPIN_AUTOSCALE,p_end,
    gap,L"gapMM",TYPE_FLOAT,P_ANIMATABLE,IDS_GAP,
        p_default,3.0f,p_range,0.1f,1000.0f,
        p_ui,2,TYPE_SPINNER,EDITTYPE_FLOAT,GAP_EDIT,GAP_SPIN,SPIN_AUTOSCALE,p_end,
    stagger,L"stagger",TYPE_BOOL,0,IDS_STAGGER,
        p_default,FALSE,p_end,
    origin_u,L"originUMM",TYPE_FLOAT,P_ANIMATABLE,IDS_U,
        p_default,0.0f,p_range,-100000.0f,100000.0f,
        p_ui,2,TYPE_SPINNER,EDITTYPE_FLOAT,U_EDIT,U_SPIN,1.0f,p_end,
    origin_v,L"originVMM",TYPE_FLOAT,P_ANIMATABLE,IDS_V,
        p_default,0.0f,p_range,-100000.0f,100000.0f,
        p_ui,2,TYPE_SPINNER,EDITTYPE_FLOAT,V_EDIT,V_SPIN,1.0f,p_end,
    min_cut,L"minimumCutMM",TYPE_FLOAT,P_ANIMATABLE,IDS_CUT,
        p_default,0.0f,p_range,0.0f,10000.0f,
        p_ui,2,TYPE_SPINNER,EDITTYPE_FLOAT,CUT_EDIT,CUT_SPIN,1.0f,p_end,
    plane,L"patternPlane",TYPE_INT,0,IDS_PLANE,
        p_default,0,p_range,0,2,p_ui,0,TYPE_RADIO,3,XY_RADIO,YZ_RADIO,ZX_RADIO,
        p_vals,0,1,2,p_end,
    feedback,L"lastEvaluation",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,
        p_accessor,&accessor,p_end,
    pattern_id,L"patternID",TYPE_INT,0,IDS_PATTERN,
        p_default,-1,p_range,-1,20,p_end,
    seed_id,L"patternSeed",TYPE_INT,0,IDS_SEED,
        p_default,0,p_range,0,1000000,p_ui,3,TYPE_SPINNER,EDITTYPE_INT,SEED_EDIT,SEED_SPIN,1.0f,p_end,
    density_id,L"densityPercent",TYPE_INT,P_ANIMATABLE,IDS_DENSITY,
        p_default,100,p_range,0,100,p_ui,3,TYPE_SPINNER,EDITTYPE_INT,DENSITY_EDIT,DENSITY_SPIN,1.0f,p_end,
    variation_id,L"heightVariationPercent",TYPE_INT,P_ANIMATABLE,IDS_VARIATION,
        p_default,0,p_range,0,100,p_ui,3,TYPE_SPINNER,EDITTYPE_INT,VAR_EDIT,VAR_SPIN,1.0f,p_end,
    rotation_id,L"patternAngle",TYPE_FLOAT,P_ANIMATABLE,IDS_ANGLE,
        p_default,0.0f,p_range,-360000.0f,360000.0f,p_ui,1,TYPE_SPINNER,EDITTYPE_FLOAT,ANGLE_EDIT,ANGLE_SPIN,0.5f,p_end,
    layerSource,L"layerSource",TYPE_INODE,0,IDS_LAYERS,p_end,
    layerType,L"layerType",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerOrder,L"layerOrder",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerMuted,L"layerMuted",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerSolo,L"layerSolo",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerChance,L"layerChance",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,100,p_end,
    layerSeed,L"layerSeed",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerWorld,L"layerWorld",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerProjection,L"layerProjection",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerLow,L"layerLow",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerHigh,L"layerHigh",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,100,p_end,
    layerCurve,L"layerCurve",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerInvert,L"layerInvert",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerLevel,L"layerLevel",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,100,p_end,
    layerSelection,L"layerSelection",TYPE_INT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,0,p_end,
    layerRadiusMM,L"layerRadiusMM",TYPE_FLOAT_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_default,500.0f,p_end,
    layerScale,L"layerScale",TYPE_POINT3_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_end,
    layerMoveMM,L"layerMoveMM",TYPE_POINT3_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_end,
    layerTurn,L"layerTurn",TYPE_POINT3_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_end,
    layerNode,L"layerNode",TYPE_INODE_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_end,
    layerMap,L"layerMap",TYPE_TEXMAP_TAB,tectonkit::LayerStack::capacity,0,IDS_LAYERS,p_end,
    repeatCount,L"repeatCount",TYPE_INT,0,IDS_REPEAT,p_default,0,p_range,0,tectonkit::Repeat::capacity,p_end,
    repeatAxis,L"repeatAxis",TYPE_INT,0,IDS_REPEAT,p_default,0,p_range,0,3,p_end,
    repeatPhase,L"repeatPhase",TYPE_INT,0,IDS_REPEAT,p_default,0,p_range,-1000000,1000000,p_end,
    repeatStepMM,L"repeatStepMM",TYPE_POINT3,0,IDS_REPEAT,p_default,Point3(0,0,0),p_end,
    repeatExtraMM,L"repeatExtraMM",TYPE_POINT3_TAB,tectonkit::Repeat::capacity,0,IDS_REPEAT,p_end,
    repeatOmit,L"repeatOmit",TYPE_INT_TAB,tectonkit::Repeat::capacity,0,IDS_REPEAT,p_default,0,p_end,
    clipAfter,L"clipAfter",TYPE_BOOL,0,IDS_REPEAT,p_default,FALSE,p_end,
    motifData,L"motifData",TYPE_STRING,0,IDS_MOTIF,p_default,L"",p_end,
    uvMode,L"uvMode",TYPE_INT_TAB,4,0,IDS_SURFACE,p_default,0,p_end,
    uvWidth,L"uvWidthMM",TYPE_FLOAT_TAB,4,0,IDS_SURFACE,p_default,1000.0f,p_end,
    uvHeight,L"uvHeightMM",TYPE_FLOAT_TAB,4,0,IDS_SURFACE,p_default,1000.0f,p_end,
    uvAngle,L"uvAngle",TYPE_FLOAT_TAB,4,0,IDS_SURFACE,p_default,0.0f,p_end,
    uvOffset,L"uvOffset",TYPE_POINT3_TAB,4,0,IDS_SURFACE,p_end,
    uvJitter,L"uvJitter",TYPE_POINT3_TAB,4,0,IDS_SURFACE,p_end,
    surfaceSeed,L"surfaceSeed",TYPE_INT,0,IDS_SURFACE,p_default,0,p_end,
    weightedIDs,L"weightedIDs",TYPE_BOOL,0,IDS_SURFACE,p_default,FALSE,p_end,
    materialIDs,L"materialIDs",TYPE_INT_TAB,16,0,IDS_SURFACE,p_default,1,p_end,
    materialWeights,L"materialWeights",TYPE_INT_TAB,16,0,IDS_SURFACE,p_default,0,p_end,
    replaceIDs,L"replaceIDs",TYPE_BOOL,0,IDS_SURFACE,p_default,FALSE,p_end,
    replaceUV,L"replaceUV",TYPE_BOOL,0,IDS_SURFACE,p_default,FALSE,p_end,
    edgeProfile,L"edgeProfile",TYPE_INT,0,IDS_EDGES,p_default,0,p_end,
    edgeWidthMM,L"edgeWidthMM",TYPE_FLOAT,0,IDS_EDGES,p_default,2.f,p_end,
    edgeDepthMM,L"edgeDepthMM",TYPE_FLOAT,0,IDS_EDGES,p_default,1.f,p_end,
    edgeSegments,L"edgeSegments",TYPE_INT,0,IDS_EDGES,p_default,4,p_end,
    edgeBottom,L"edgeBottom",TYPE_BOOL,0,IDS_EDGES,p_default,FALSE,p_end,
    smoothEdges,L"smoothEdges",TYPE_BOOL,0,IDS_EDGES,p_default,FALSE,p_end,
    explicitNormals,L"explicitNormals",TYPE_BOOL,0,IDS_EDGES,p_default,FALSE,p_end,
    creaseAngle,L"creaseAngle",TYPE_FLOAT,0,IDS_EDGES,p_default,35.f,p_end,
    gapV,L"gapVMM",TYPE_FLOAT,0,IDS_REPEAT,p_default,0.f,p_end,
    rowPercent,L"rowOffsetPercent",TYPE_FLOAT,0,IDS_REPEAT,p_default,0.f,p_end,
    fitPanels,L"fitPanels",TYPE_BOOL,0,IDS_REPEAT,p_default,FALSE,p_end,
    backgroundChecks,L"backgroundChecks",TYPE_BOOL,0,IDS_LAYERS,p_default,FALSE,p_ui,8,TYPE_SINGLECHECKBOX,BG_CHECKS,p_end,
    checkPending,L"checkPending",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    checkReuse,L"checkedPanelsReused",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    markedEdges,L"conflictEdgeCount",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    checkPanels,L"checkPanels",TYPE_BOOL,0,IDS_LAYERS,p_default,FALSE,p_ui,8,TYPE_SINGLECHECKBOX,CHECK_PANELS,p_end,
    resolvePanels,L"resolvePanels",TYPE_BOOL,0,IDS_LAYERS,p_default,FALSE,p_ui,8,TYPE_SINGLECHECKBOX,RESOLVE_PANELS,p_end,
    clearanceMM,L"panelClearanceMM",TYPE_FLOAT,0,IDS_LAYERS,p_default,0.f,p_range,0.f,100000.f,p_ui,8,TYPE_SPINNER,EDITTYPE_FLOAT,CLEAR_EDIT,CLEAR_SPIN,.1f,p_end,
    minVolume,L"minimumVolumeCM3",TYPE_FLOAT,0,IDS_LAYERS,p_default,0.f,p_range,0.f,100000000.f,p_ui,8,TYPE_SPINNER,EDITTYPE_FLOAT,VOLUME_EDIT,VOLUME_SPIN,1.f,p_end,
    guideSlot,L"guideSlot",TYPE_INT,0,IDS_LAYERS,p_default,0,p_range,0,16,p_ui,3,TYPE_SPINNER,EDITTYPE_INT,GUIDE_EDIT,GUIDE_SPIN,1.0f,p_end,
    draftLines,L"draftLineCount",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    groupDraws,L"groupPreviewDraws",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    draftDraws,L"draftDrawCount",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    guideLines,L"guideLineCount",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    guideCacheHits,L"guideCacheHits",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    overlapPairs,L"overlapPairs",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    followSpline,L"followSpline",TYPE_BOOL,0,IDS_PATH,p_default,FALSE,p_end,
    pathHeight,L"pathHeightMM",TYPE_FLOAT,0,IDS_PATH,p_default,2400.f,p_end,
    pathDirection,L"reversePath",TYPE_BOOL,0,IDS_PATH,p_default,FALSE,p_end,
    pathAlign,L"pathAlignment",TYPE_INT,0,IDS_PATH,p_default,0,p_end,
    pathShift,L"pathOffsetMM",TYPE_FLOAT,0,IDS_PATH,p_default,0.f,p_end,
    pathSeam,L"pathSeamPercent",TYPE_FLOAT,0,IDS_PATH,p_default,0.f,p_end,
    pathCorner,L"pathCorner",TYPE_INT,0,IDS_PATH,p_default,0,p_end,
    pathSize,L"pathRadiusMM",TYPE_FLOAT,0,IDS_PATH,p_default,100.f,p_end,
    pathTolerance,L"pathToleranceMM",TYPE_FLOAT,0,IDS_PATH,p_default,.5f,p_range,.01f,100.f,p_ui,0,TYPE_SPINNER,EDITTYPE_FLOAT,RES_EDIT,RES_SPIN,.01f,p_end,
    pathBend,L"pathBendMode",TYPE_INT,0,IDS_PATH,p_default,0,p_end,
    pathSplit,L"pathSplitCorners",TYPE_BOOL,0,IDS_PATH,p_default,FALSE,p_end,
    pathSplitAngle,L"pathSplitAngle",TYPE_FLOAT,0,IDS_PATH,p_default,35.f,p_end,
    pathJoint,L"pathJointMM",TYPE_FLOAT,0,IDS_PATH,p_default,0.f,p_end,
    projectExact,L"clipTargetBoundary",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_EXACT,p_end,
    projectAdaptive,L"adaptiveProjection",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_ADAPT,p_end,
    projectTolerance,L"projectionToleranceMM",TYPE_FLOAT,0,IDS_CONFORM,p_default,1.f,p_range,.001f,10000.f,p_ui,4,TYPE_SPINNER,EDITTYPE_FLOAT,CONF_TOL,CONF_TSPIN,.1f,p_end,
    projectPreserve,L"preserveSurfaceJoints",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_JOINT,p_end,
    projectGuides,L"projectionGuides",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_GUIDES,p_end,
    projectReused,L"projectionCacheHit",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectRefined,L"projectionRefined",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectOn,L"conformMesh",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_end,
    projectNode,L"conformTarget",TYPE_INODE,0,IDS_CONFORM,p_ui,0,TYPE_PICKNODEBUTTON,CONF_TARGET,p_end,
    projectSelected,L"selectedFacesOnly",TYPE_BOOL,0,IDS_CONFORM,p_default,FALSE,p_ui,0,TYPE_SINGLECHECKBOX,CONF_SELECT,p_end,
    projectMode,L"conformMode",TYPE_INT,0,IDS_CONFORM,p_default,0,p_range,0,1,p_ui,4,TYPE_RADIO,2,CONF_RIGID,CONF_DEFORM,p_vals,0,1,p_end,
    projectAlign,L"alignToNormals",TYPE_BOOL,0,IDS_CONFORM,p_default,TRUE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_ALIGN,p_end,
    projectSmooth,L"smoothTargetNormals",TYPE_BOOL,0,IDS_CONFORM,p_default,TRUE,p_ui,4,TYPE_SINGLECHECKBOX,CONF_SMOOTH,p_end,
    projectReach,L"projectionReachMM",TYPE_FLOAT,0,IDS_CONFORM,p_default,1000.f,p_range,.1f,100000.f,p_ui,4,TYPE_SPINNER,EDITTYPE_FLOAT,CONF_DIST,CONF_DSPIN,1.f,p_end,
    projectOffset,L"projectionOffsetMM",TYPE_FLOAT,0,IDS_CONFORM,p_default,0.f,p_range,-100000.f,100000.f,p_ui,4,TYPE_SPINNER,EDITTYPE_FLOAT,CONF_OFFSET,CONF_OSPIN,.1f,p_end,
    projectSteps,L"projectionSteps",TYPE_INT,0,IDS_CONFORM,p_default,1,p_range,0,3,p_ui,4,TYPE_SPINNER,EDITTYPE_INT,CONF_STEPS,CONF_SSPIN,1.f,p_end,
    projectFaces,L"projectionFaces",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectIgnored,L"projectionIgnored",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectPlaced,L"projectionPlaced",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectMissed,L"projectionMissed",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectDistant,L"projectionDistant",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    projectMultiple,L"projectionMultiple",TYPE_INT,P_TRANSIENT|P_READ_ONLY,IDS_STATUS,p_accessor,&accessor,p_end,
    pathUnwrap,L"pathUnwrapped",TYPE_BOOL,0,IDS_PATH,p_default,TRUE,p_end,
    borderMM,L"boundaryClearanceMM",TYPE_FLOAT,0,IDS_OPENINGS,p_default,0.f,p_end,
    revealMM,L"openingClearanceMM",TYPE_FLOAT,0,IDS_OPENINGS,p_default,0.f,p_end,
    openingType,L"openingType",TYPE_INT_TAB,16,0,IDS_OPENINGS,p_default,0,p_end,
    openingU,L"openingUMM",TYPE_FLOAT_TAB,16,0,IDS_OPENINGS,p_default,0.f,p_end,
    openingV,L"openingVMM",TYPE_FLOAT_TAB,16,0,IDS_OPENINGS,p_default,0.f,p_end,
    openingWidth,L"openingWidthMM",TYPE_FLOAT_TAB,16,0,IDS_OPENINGS,p_default,900.f,p_end,
    openingHeight,L"openingHeightMM",TYPE_FLOAT_TAB,16,0,IDS_OPENINGS,p_default,2100.f,p_end,
    openingNode,L"openingNode",TYPE_INODE_TAB,16,0,IDS_OPENINGS,p_end,
    viewportDraft,L"viewportDraft",TYPE_BOOL,0,IDS_TITLE,p_default,FALSE,p_ui,9,TYPE_SINGLECHECKBOX,DRAFT_ON,p_end,
    normalBias,L"normalBias",TYPE_FLOAT,0,IDS_EDGES,p_default,0.f,p_end,
    p_end);
// clang-format on

tectonkit::PathSettings read_path(IParamBlock2& pb, TimeValue t) {
    tectonkit::PathSettings p;
    p.enabled = pb.GetInt(followSpline, t) != 0;
    p.height = pb.GetFloat(pathHeight, t);
    p.reverse = pb.GetInt(pathDirection, t) != 0;
    p.alignment = tectonkit::Alignment(pb.GetInt(pathAlign, t));
    p.offset = pb.GetFloat(pathShift, t);
    p.seam = pb.GetFloat(pathSeam, t);
    p.join = tectonkit::Join(pb.GetInt(pathCorner, t));
    p.radius = pb.GetFloat(pathSize, t);
    p.tolerance = pb.GetFloat(pathTolerance, t);
    p.unwrapped = pb.GetInt(pathUnwrap, t) != 0;
    p.bend = tectonkit::Bend(pb.GetInt(pathBend, t));
    p.split_corners = pb.GetInt(pathSplit, t) != 0;
    p.split_angle = pb.GetFloat(pathSplitAngle, t);
    p.corner_gap = pb.GetFloat(pathJoint, t);
    return p;
}
bool extract_route(ShapeObject& shape, TimeValue t, double scale,
                   tectonkit::planar::Boundary& input, double& z, int axis,
                   tectonkit::PathSettings& p) {
    if (!p.valid() || shape.NumberOfCurves(t) != 1 || !shape.CanMakeBezier() ||
        shape.NumberOfPieces(t, 0) < 1 || shape.NumberOfPieces(t, 0) > 2047)
        return false;
    BezierShape bez;
    shape.MakeBezier(t, bez);
    if (bez.SplineCount() != 1)
        return false;
    auto* curve = bez.GetSpline(0);
    if (!curve || curve->Segments() < 1 || curve->Segments() > 2047)
        return false;
    p.closed = curve->Closed() != 0;
    if (curve->KnotCount() != curve->Segments() + (p.closed ? 0 : 1))
        return false;
    auto& points = input.emplace_back();
    z = curve->GetKnotPoint(0)[(axis + 2) % 3] * scale;
    if (!(std::abs(z) <= 100000))
        return false;
    bool planar = true;
    auto project = [&](Point3 v) {
        planar &= std::abs(v[(axis + 2) % 3] * scale - z) <= .01;
        return tectonkit::planar::Point2{v[axis] * scale, v[(axis + 1) % 3] * scale};
    };
    points.push_back(project(curve->GetKnotPoint(0)));
    for (int i = 0; i < curve->Segments(); ++i) {
        int next = (i + 1) % curve->KnotCount();
        auto end = project(curve->GetKnotPoint(next));
        if (IsSplineSegmentEffectivelyLinear(curve, i, .000001f)) {
            if (points.size() >= 2048)
                return false;
            points.push_back(end);
        } else {
            auto a = project(curve->GetOutVec(i)), b = project(curve->GetInVec(next));
            if (!tectonkit::append_cubic(points, a, b, end, p.tolerance))
                return false;
        }
    }
    if (p.closed)
        points.pop_back();
    return planar;
}
bool extract(ShapeObject& shape, TimeValue t, double scale, tectonkit::planar::Boundary& rings,
             double& z, int axis) {
    constexpr int limit = static_cast<int>(tectonkit::planar::max_points);
    const int curves = shape.NumberOfCurves(t);
    if (curves < 1 || curves > limit / 3 || !shape.CanMakeBezier())
        return false;
    int remaining = limit;
    for (int i = 0; i < curves; ++i) {
        int pieces = shape.NumberOfPieces(t, i);
        if (pieces < 3 || pieces > remaining || !shape.CurveClosed(t, i))
            return false;
        remaining -= pieces;
    }
    BezierShape bez;
    shape.MakeBezier(t, bez);
    if (bez.SplineCount() != curves)
        return false;
    remaining = limit;
    for (int i = 0; i < curves; ++i) {
        auto* spline = bez.GetSpline(i);
        if (!spline || !spline->Closed() || spline->KnotCount() < 3 ||
            spline->KnotCount() > remaining)
            return false;
        remaining -= spline->KnotCount();
        auto& ring = rings.emplace_back();
        for (int k = 0; k < spline->KnotCount(); ++k) {
            if (!IsSplineSegmentEffectivelyLinear(spline, k, 0.000001f))
                return false;
            auto p = spline->GetKnotPoint(k);
            // Cyclic permutations preserve winding and positive extrusion.
            p = Point3(p[axis], p[(axis + 1) % 3], p[(axis + 2) % 3]);
            if (i == 0 && k == 0)
                z = p.z * scale;
            if (!std::isfinite(z) || std::abs(z) > 100000 || !(std::abs(p.z * scale - z) <= 0.01))
                return false;
            ring.push_back({p.x * scale, p.y * scale});
        }
    }
    return true;
}

// Exclusively checked out by one evaluation. Never hold pointers into a published Max object.
struct ConversionCache {
    inline static std::atomic<size_t> reserved{0};
    struct Reservation {
        size_t size = 0;
        ~Reservation() { reserved.fetch_sub(size); }
        bool acquire(size_t amount) {
            auto used = reserved.load();
            do {
                if (amount > (256u << 20) - used)
                    return false;
            } while (!reserved.compare_exchange_weak(used, used + amount));
            size = amount;
            return true;
        }
    } reservation;
    double scale = 0, z = 0;
    int axis = -1;
    std::vector<tectonkit::Point> source;
    std::vector<Point3> vertices;
    std::vector<Face> faces;
    int reusedVertices = 0, reusedFaces = 0;
    static size_t bytes(size_t nv, size_t nf) {
        return nv * (sizeof(Point3) + sizeof(tectonkit::Point)) + nf * sizeof(Face);
    }
    static std::shared_ptr<ConversionCache>
    prepare(std::shared_ptr<ConversionCache> old,
            const tectonkit::PatternGeometry& geometryResult) noexcept try {
        const auto nv = geometryResult.mesh.vertices.size(),
                   nf = geometryResult.mesh.triangles.size();
        MEMORYSTATUSEX info{};
        info.dwLength = sizeof(info);
        if (nf < 4096 || bytes(nv, nf) > (64u << 20) || !GlobalMemoryStatusEx(&info) ||
            bytes(nv, nf) > info.ullAvailPhys / 32)
            return {};
        if (old && old->vertices.size() == nv && old->faces.size() == nf)
            return old;
        old.reset();
        auto result = std::make_shared<ConversionCache>();
        if (!result->reservation.acquire(bytes(nv, nf)))
            return {};
        result->source.resize(nv);
        result->vertices.resize(nv);
        result->faces.resize(nf);
        return result;
    } catch (...) {
        return {};
    }
};
bool convert(const tectonkit::PatternGeometry& geometryResult, Mesh& target, double scale, double z,
             int axis, ConversionCache* cache = nullptr,
             const tectonkit::Execution* run = nullptr) {
    // Reject inconsistent side arrays before writing to SDK-owned buffers.
    const auto facesCount = geometryResult.mesh.triangles.size();
    if (geometryResult.visible.size() != facesCount ||
        (!geometryResult.smoothing.empty() && geometryResult.smoothing.size() != facesCount) ||
        (!geometryResult.normals.empty() && geometryResult.normals.size() != facesCount))
        return false;
    for (const auto& range : geometryResult.surfaces) {
        if (range.first_face > facesCount || range.materials.size() > facesCount - range.first_face)
            return false;
        for (int channel = 0; channel < tectonkit::SurfaceSettings::channels; ++channel) {
            auto& channelMap = range.map(channel);
            if (channelMap.triangles.size() > facesCount - range.first_face)
                return false;
            for (auto& face : channelMap.triangles)
                for (auto index : face)
                    if (index >= channelMap.vertices.size())
                        return false;
        }
    }
    const int nv = static_cast<int>(geometryResult.mesh.vertices.size());
    const int nf = static_cast<int>(geometryResult.mesh.triangles.size());
    if (!target.setNumVerts(nv) || !target.setNumFaces(nf))
        return false;
    const bool compatible = cache && cache->scale == scale && cache->axis == axis && cache->z == z;
    std::vector<unsigned char> dirty(compatible ? nv : 0);
    if (cache) {
        cache->scale = scale;
        cache->axis = axis;
        cache->z = z;
        cache->reusedVertices = cache->reusedFaces = 0;
    }
    for (int i = 0; i < nv; ++i) {
        if (run && i % 8192 == 0 && run->cancelled())
            return false;
        const auto& p = geometryResult.mesh.vertices[i];
        if (compatible && cache->source[i] == p) {
            target.verts[i] = cache->vertices[i];
            ++cache->reusedVertices;
            continue;
        }
        if (compatible)
            dirty[i] = 1;
        Point3 v(static_cast<float>(p.x / scale), static_cast<float>(p.y / scale),
                 static_cast<float>((p.z + z) / scale));
        // Reject conversion if distinct 0.1 mm lattice coordinates could coalesce.
        if (!(std::abs(v.x * scale - p.x) < 0.05 && std::abs(v.y * scale - p.y) < 0.05 &&
              std::abs(v.z * scale - (p.z + z)) < 0.05))
            return false;
        target.setVert(i, Point3(v[(3 - axis) % 3], v[(4 - axis) % 3], v[(5 - axis) % 3]));
        if (cache) {
            cache->source[i] = p;
            cache->vertices[i] = target.verts[i];
        }
    }
    for (int i = 0; i < nf; ++i) {
        auto [a, b, c] = geometryResult.mesh.triangles[i];
        if (run && i % 8192 == 0 && run->cancelled())
            return false;
        if (a >= unsigned(nv) || b >= unsigned(nv) || c >= unsigned(nv))
            return false;
        if (compatible && !dirty[a] && !dirty[b] && !dirty[c]) {
            const Face& old = cache->faces[i];
            if (old.v[0] == a && old.v[1] == b && old.v[2] == c &&
                old.smGroup ==
                    (geometryResult.smoothing.empty() ? 0 : geometryResult.smoothing[i]) &&
                (old.getEdgeVis(0) | old.getEdgeVis(1) | old.getEdgeVis(2)) ==
                    geometryResult.visible[i]) {
                target.faces[i] = old;
                ++cache->reusedFaces;
                continue;
            }
        }
        // Rotated intersections can be closer than one input tick.
        const auto n =
            CrossProd(target.verts[b] - target.verts[a], target.verts[c] - target.verts[a]);
        if (!(DotProd(n, n) > 0))
            return false;
        auto& face = target.faces[i];
        face.setVerts(a, b, c);
        face.setMatID(0);
        face.setSmGroup(geometryResult.smoothing.empty() ? 0 : geometryResult.smoothing[i]);
        const auto mask = geometryResult.visible[i];
        face.setEdgeVisFlags(mask & 1, (mask >> 1) & 1, (mask >> 2) & 1);
        // Cache the base face before applying the current material IDs.
        if (cache)
            cache->faces[i] = face;
    }
    for (auto& range : geometryResult.surfaces)
        for (int i = 0; i < int(range.materials.size()); ++i)
            target.faces[int(range.first_face) + i].setMatID(range.materials[i]);
    for (int channel = 1; channel <= tectonkit::SurfaceSettings::channels; ++channel) {
        int maps = 0;
        for (auto& range : geometryResult.surfaces)
            maps += int(range.map(channel - 1).vertices.size());
        if (!maps)
            continue;
        target.setMapSupport(channel, TRUE);
        target.setNumMapVerts(channel, maps + 1);
        target.setNumMapFaces(channel, nf);
        auto* vertices = target.mapVerts(channel);
        auto* faces = target.mapFaces(channel);
        if (!vertices || !faces || target.getNumMapVerts(channel) != maps + 1 ||
            target.getNumMapFaces(channel) != nf)
            return false;
        vertices[0] = UVVert(0, 0, 0);
        for (int i = 0; i < nf; ++i)
            faces[i].setTVerts(0, 0, 0);
        int next = 1;
        for (auto& range : geometryResult.surfaces) {
            auto& uv = range.map(channel - 1);
            int base = next;
            for (auto p : uv.vertices)
                vertices[next++] = UVVert(float(p.x), float(p.y), float(p.z));
            for (int i = 0; i < int(uv.triangles.size()); ++i) {
                auto [a, b, c] = uv.triangles[i];
                faces[int(range.first_face) + i].setTVerts(base + a, base + b, base + c);
            }
        }
    }
    target.InvalidateTopologyCache();
    target.InvalidateGeomCache();
    if (!geometryResult.normals.empty()) {
        target.SpecifyNormals();
        auto* ns = target.GetSpecifiedNormals();
        if (!ns)
            return false;
        ns->SetParent(&target);
        if (!ns->SetNumFaces(nf) || !ns->SetNumNormals(nf * 3))
            return false;
        for (int i = 0; i < nf; ++i)
            for (int j = 0; j < 3; ++j) {
                const auto p = geometryResult.normals[i][j];
                Point3 v(float(p.x), float(p.y), float(p.z));
                int k = i * 3 + j;
                ns->Normal(k) = Point3(v[(3 - axis) % 3], v[(4 - axis) % 3], v[(5 - axis) % 3]);
                ns->SetNormalExplicit(k, true);
                ns->Face(i).SetNormalID(j, k);
                ns->Face(i).SetSpecified(j, true);
            }
        ns->SetFlag(MESH_NORMAL_NORMALS_BUILT | MESH_NORMAL_NORMALS_COMPUTED |
                    MESH_NORMAL_MODIFIER_SUPPORT);
    }
    return true;
}

enum Status {
    waiting = -1,
    source = -2,
    dimensions = -3,
    loops = -4,
    edges = -5,
    size_limit = -6,
    empty = -7,
    conversion = -8,
    failure = -9,
    bounds = -10,

    board_error = -13,
    layer_error = -14,
    repeat_error = -15,
    motif_error = -16,
    surface_error = -17,
    edge_error = -18,
    path_error = -19,
    opening_error = -20,
    target_error = -21,
    miss_error = -22,
    cancel_error = -23
};
const wchar_t* message(int status) {
    if (status >= 0)
        return status == 0 ? L"Ready." : L"Ready. Undersized pieces removed.";
    switch (status) {
    case opening_error:
        return L"Check openings, clearances and closed spline sources. Cuts must stay separate.";
    case path_error:
        return L"Use one planar spline. Check turns, length, offset and thickness.";
    case edge_error:
        return L"Check edge profile and angle settings.";
    case target_error:
        return L"Check mesh, selection and plane. Joint fitting needs an unfoldable patch.";
    case cancel_error:
        return L"Generation paused or cancelled. Resume or change a setting to retry.";
    case miss_error:
        return L"No panels hit. Check the target, face selection and reach.";
    case surface_error:
        return L"Check UV dimensions, transforms and material weights.";
    case motif_error:
        return L"Open Pattern Editor and load a valid pattern.";
    case repeat_error:
        return L"Check repeat offsets. Each combined axis must be within 100,000 mm.";
    case layer_error:
        return L"Check layer settings, node, camera and bitmap sources.";
    case board_error:
        return L"Herringbone needs Width at least as large as Depth.";
    case waiting:
        return L"Waiting for spline or mesh input.";
    case source:
        return L"Use closed straight splines (128 knots max). For a wall choose Follow Path.";
    case dimensions:
        return L"Check size, joint width, origin and Min Piece.";
    case loops:
        return L"Check for collapsed or crossing edges and touching or nested holes.";
    case edges:
        return L"Align straight edges with the selected local axes.";
    case size_limit:
        return L"Layout too dense. Increase panel size or reduce extent.";
    case empty:
        return L"No pieces remain. Check Density, Influence Layers and Min Piece.";
    case conversion:
        return L"Mesh conversion failed. Check local scale and precision.";
    case bounds:
        return L"Keep coordinates within 100,000 mm and use at most 128 knots.";
    default:
        return L"Evaluation failed. Input preserved.";
    }
}
int diagnose(const tectonkit::PatternResult& result) {
    using namespace tectonkit;
    if (auto* data = std::get_if<PatternGeometry>(&result))
        return static_cast<int>(data->discarded_pieces);
    if (auto* err = std::get_if<planar::Error>(&result)) {
        switch (*err) {
        case planar::Error::non_orthogonal:
            return edges;
        case planar::Error::limit:
            return bounds;
        case planar::Error::allocation:
            return failure;
        default:
            return loops;
        }
    }
    switch (std::get<PatternError>(result)) {
    case PatternError::cancelled:
        return cancel_error;
    case PatternError::invalid_target:
        return target_error;
    case PatternError::no_projection:
        return miss_error;
    case PatternError::invalid_openings:
        return opening_error;
    case PatternError::invalid_path:
        return path_error;
    case PatternError::empty:
        return empty;
    case PatternError::budget:
    case PatternError::work_limit:
        return size_limit;
    case PatternError::invalid_dimensions:
        return dimensions;
    default:
        return failure;
    }
}

bool read_image(Texmap& map, TimeValue t, tectonkit::GrayField& image,
                std::size_t budget = tectonkit::LayerStack::pixel_limit) {
    if (map.ClassID() != Class_ID(BMTEX_CLASS_ID, 0))
        return false;
    auto& texture = static_cast<BitmapTex&>(map);
    MSTR resolved;
    // Max may return a placeholder even if the source cannot be resolved.
    if (!texture.GetMap().GetFullFilePath(resolved))
        return false;
    auto* bitmap = texture.GetBitmap(t);
    if (!bitmap)
        return false;
    const int width = bitmap->Width(), height = bitmap->Height();
    constexpr int limit = static_cast<int>(tectonkit::LayerStack::max_side);
    if (width <= 0 || height <= 0 || width > limit || height > limit)
        return false;
    image.width = static_cast<std::size_t>(width);
    image.height = static_cast<std::size_t>(height);
    if (image.width * image.height > budget)
        return false;
    image.pixels.reserve(image.width * image.height);
    std::vector<BMM_Color_64> row(image.width);
    for (int y = 0; y < height; ++y) {
        if (!bitmap->GetLinearPixels(0, y, width, row.data()))
            return false;
        for (auto px : row) {
            const auto gray = (2126U * px.r + 7152U * px.g + 722U * px.b + 1285000U) / 2570000U;
            image.pixels.push_back(static_cast<std::uint8_t>(gray));
        }
    }
    return true;
}

template <class Project, class Lines>
bool read_guide(INode* path, TimeValue t, Project project, Lines& lines) {
    auto* obj = path->EvalWorldState(t).obj;
    if (!obj || obj->SuperClassID() != SHAPE_CLASS_ID)
        return false;
    auto& shape = *static_cast<ShapeObject*>(obj);
    constexpr int limit = static_cast<int>(tectonkit::LayerStack::max_segments);
    const int curves = shape.NumberOfCurves(t);
    if (curves < 1 || curves > limit || !shape.CanMakeBezier())
        return false;
    int remaining = limit;
    for (int i = 0; i < curves; ++i) {
        const int count = shape.NumberOfPieces(t, i);
        if (count < 1 || count > remaining)
            return false;
        remaining -= count;
    }
    BezierShape bez;
    shape.MakeBezier(t, bez);
    if (bez.SplineCount() != curves)
        return false;
    const auto world = path->GetObjectTM(t);
    for (int i = 0; i < curves; ++i) {
        auto* spline = bez.GetSpline(i);
        if (!spline || spline->Segments() < 1 || spline->Segments() > limit)
            return false;
        for (int k = 0; k < spline->Segments(); ++k) {
            const int steps = IsSplineSegmentEffectivelyLinear(spline, k, 0.000001f) ? 1 : 16;
            if (lines.size() + static_cast<std::size_t>(steps) > limit)
                return false;
            auto last = project(spline->GetKnotPoint(k) * world);
            for (int j = 1; j <= steps; ++j) {
                auto next = project(spline->InterpBezier3D(k, float(j) / float(steps)) * world);
                lines.push_back({last, next});
                last = next;
            }
        }
    }
    return !lines.empty();
}
tectonkit::Point vector_mm(Point3 p, double scale) {
    return {p.x * scale, p.y * scale, p.z * scale};
}
tectonkit::EdgeSettings read_edges(IParamBlock2& pb, TimeValue t) {
    tectonkit::EdgeSettings e;
    e.profile = tectonkit::EdgeProfile(pb.GetInt(edgeProfile, t));
    e.width = pb.GetFloat(edgeWidthMM, t);
    e.depth = pb.GetFloat(edgeDepthMM, t);
    e.segments = pb.GetInt(edgeSegments, t);
    e.bottom = pb.GetInt(edgeBottom, t) != 0;
    e.smooth = pb.GetInt(smoothEdges, t) != 0;
    e.explicit_normals = pb.GetInt(explicitNormals, t) != 0;
    e.angle = pb.GetFloat(creaseAngle, t);
    e.bias = pb.GetFloat(normalBias, t);
    return e;
}
tectonkit::SurfaceSettings read_surface(IParamBlock2& pb, TimeValue t) {
    tectonkit::SurfaceSettings s;
    s.seed = pb.GetInt(surfaceSeed, t);
    s.weighted = pb.GetInt(weightedIDs, t) != 0;
    s.replace_uv = pb.GetInt(replaceUV, t) != 0;
    s.replace_ids = pb.GetInt(replaceIDs, t) != 0;
    for (int i = 0; i < s.channels; ++i) {
        auto& row = s.maps[i];
        row.mode = static_cast<tectonkit::Mapping>(pb.GetInt(uvMode, t, i));
        row.size = {pb.GetFloat(uvWidth, t, i), pb.GetFloat(uvHeight, t, i),
                    pb.GetFloat(uvAngle, t, i)};
        row.offset = vector_mm(pb.GetPoint3(uvOffset, t, i), 1);
        row.jitter = vector_mm(pb.GetPoint3(uvJitter, t, i), 1);
    }
    for (int i = 0; i < s.slot_count; ++i)
        s.palette[i] = {pb.GetInt(materialIDs, t, i), pb.GetInt(materialWeights, t, i)};
    return s;
}
tectonkit::Repeat read_repeat(IParamBlock2& pb, TimeValue t) {
    tectonkit::Repeat r;
    r.gap_v_mm = pb.GetFloat(gapV, t);
    r.row_percent = pb.GetFloat(rowPercent, t);
    r.fit = pb.GetInt(fitPanels, t) != 0;
    r.count = pb.GetInt(repeatCount, t);
    r.phase = pb.GetInt(repeatPhase, t);
    r.by = static_cast<tectonkit::RepeatBy>(pb.GetInt(repeatAxis, t));
    r.step = vector_mm(pb.GetPoint3(repeatStepMM, t), 1);
    for (int i = 0; i < r.capacity; ++i) {
        r.extra[i] = vector_mm(pb.GetPoint3(repeatExtraMM, t, i), 1);
        r.omit[i] = pb.GetInt(repeatOmit, t, i) != 0;
    }
    return r;
}
using tectonkit::editor::Row;
Row read_row(IParamBlock2& pb, TimeValue t, int i) {
    Row r;
    r.slot = i;
    r.kind = static_cast<tectonkit::SourceKind>(pb.GetInt(layerType, t, i));
    r.muted = pb.GetInt(layerMuted, t, i) != 0;
    r.solo = pb.GetInt(layerSolo, t, i) != 0;
    r.chance = pb.GetInt(layerChance, t, i);
    r.seed = pb.GetInt(layerSeed, t, i);
    r.world = pb.GetInt(layerWorld, t, i) != 0;
    r.projection = static_cast<tectonkit::Projection>(pb.GetInt(layerProjection, t, i));
    r.low = pb.GetInt(layerLow, t, i);
    r.high = pb.GetInt(layerHigh, t, i);
    r.curve = static_cast<tectonkit::Curve>(pb.GetInt(layerCurve, t, i));
    r.invert = pb.GetInt(layerInvert, t, i) != 0;
    r.level = pb.GetInt(layerLevel, t, i);
    r.selection = static_cast<tectonkit::Selection>(pb.GetInt(layerSelection, t, i));
    r.radius = pb.GetFloat(layerRadiusMM, t, i);
    r.scale = vector_mm(pb.GetPoint3(layerScale, t, i), 1);
    r.move = vector_mm(pb.GetPoint3(layerMoveMM, t, i), 1);
    r.turn = vector_mm(pb.GetPoint3(layerTurn, t, i), 1);
    return r;
}
Modifier* top_pattern(INode* node) {
    auto* obj = node ? node->GetObjectRef() : nullptr;
    if (!obj || obj->SuperClassID() != GEN_DERIVOB_CLASS_ID)
        return nullptr;
    auto* stack = static_cast<IDerivedObject*>(obj);
    auto* mod = stack->NumModifiers() ? stack->GetModifier(0) : nullptr;
    return mod && mod->ClassID() == patternClassId ? mod : nullptr;
}
IParamBlock2* layer_block(IParamBlock2& pb, TimeValue t) {
    auto* source = pb.GetINode(layerSource, t);
    if (!source)
        return &pb;
    auto* mod = top_pattern(source);
    auto* data = mod ? mod->GetParamBlock(0) : nullptr;
    return data && data != &pb && !data->GetINode(layerSource, t) ? data : nullptr;
}
std::vector<Row> read_rows(IParamBlock2& pb, TimeValue t) {
    std::vector<Row> rows;
    for (int i = 0; i < tectonkit::LayerStack::capacity; ++i)
        if (pb.GetInt(layerType, t, i) != 0)
            rows.push_back(read_row(pb, t, i));
    std::stable_sort(rows.begin(), rows.end(), [&](auto& a, auto& b) {
        return pb.GetInt(layerOrder, t, a.slot) < pb.GetInt(layerOrder, t, b.slot);
    });
    return rows;
}

std::wstring bitmap_path(Texmap* map);
// Follow the Max 2027 selmod and clstnode samples. The ref.h return
// comment is reversed. Batch tests exercise both independent nodes and cycles.
bool can_reference(INode* node, IParamBlock2* block) {
    return node && block && node->TestForLoop(FOREVER, block) == REF_SUCCEED;
}
bool read_target(INode* ref, INode* owner, TimeValue t, int axis, double z, double scale,
                 tectonkit::TargetMesh& target, Object* input = nullptr) {
    if (!input && (!ref || !owner || ref == owner))
        return false;
    auto* object = input ? input : ref->EvalWorldState(t).obj;
    if (!object || !object->CanConvertToType(triObjectClassID))
        return false;
    auto* tri = static_cast<TriObject*>(object->ConvertToType(t, triObjectClassID));
    if (!tri)
        return false;
    auto release = [](TriObject* p) { p->DeleteThis(); };
    std::unique_ptr<TriObject, decltype(release)> temp(tri == object ? nullptr : tri, release);
    auto& mesh = tri->GetMesh();
    auto nv = mesh.getNumVerts(), nf = mesh.getNumFaces();
    if (nv < 3 || nf < 1 || nv > 500000 || nf > 250000)
        return false;
    Matrix3 toLocal;
    if (!input) {
        auto tm = owner->GetObjTMBeforeWSM(t);
        if (!(std::abs(DotProd(tm.GetRow(0), CrossProd(tm.GetRow(1), tm.GetRow(2)))) > 1e-12f))
            return false;
        toLocal = ref->GetObjTMAfterWSM(t) * Inverse(tm);
    }
    // A float unit conversion can put a coincident target just beyond the
    // spline lattice, leaving a sliver that collapses on the way back to Max.
    auto planar_mm = [scale, input](float value) {
        const double mm = value * scale;
        if (input)
            return mm;
        const double tick = std::round(mm * 10.) / 10.;
        const double error = std::min(1e-5, std::abs(mm) * std::numeric_limits<float>::epsilon());
        return std::abs(mm - tick) <= error ? tick : mm;
    };
    for (int i = 0; i < nv; ++i) {
        auto v = mesh.verts[i] * toLocal;
        target.mesh.vertices.push_back(
            {planar_mm(v[axis]), planar_mm(v[(axis + 1) % 3]), v[(axis + 2) % 3] * scale - z});
    }
    auto& sel = mesh.FaceSel();
    for (int i = 0; i < nf; ++i) {
        auto& f = mesh.faces[i];
        target.mesh.triangles.push_back({f.v[0], f.v[1], f.v[2]});
        target.selected.push_back(i < sel.GetSize() && sel[i] ? 1 : 0);
    }
    return true;
}
bool snapshot_layers(IParamBlock2& pb, TimeValue t, INode* node, int axis, double z, double scale,
                     const std::vector<Row>& rows, tectonkit::LayerStack& stack, bool draft = false,
                     int* issue = nullptr) {
    using tectonkit::SourceKind;
    const bool solo =
        std::any_of(rows.begin(), rows.end(), [](auto& r) { return r.enabled() && r.solo; });
    auto mm = [&](Point3 p) { return vector_mm(p, scale); };
    auto pixels = stack.pixel_limit;
    for (auto& r : rows) {
        if ((solo && !r.solo) || !r.enabled())
            continue;
        if (issue)
            *issue = r.slot + 1;
        if (!r.valid())
            return false;
        auto& l = stack.rows.emplace_back();
        static_cast<tectonkit::LayerSettings&>(l) = r;
        l.id = r.slot + 1;
        if (r.world || r.kind >= SourceKind::spline) {
            if (!node)
                return false;
            auto tm = node->GetObjTMBeforeWSM(t);
            auto& f = stack.surface;
            f.x = vector_mm(tm.GetRow(axis), 1);
            f.y = vector_mm(tm.GetRow((axis + 1) % 3), 1);
            f.z = vector_mm(tm.GetRow((axis + 2) % 3), 1);
            f.origin = mm(tm.GetTrans());
            f.origin = f.apply({0, 0, z});
        }
        if (r.kind == SourceKind::image) {
            auto* map = pb.GetTexmap(layerMap, t, r.slot);
            auto release = [](BitmapTex* texture) { texture->DeleteThis(); };
            std::unique_ptr<BitmapTex, decltype(release)> temp(nullptr, release);
            if (draft && bitmap_path(map) != r.file) {
                temp.reset(NewDefaultBitmapTex());
                if (!temp)
                    return false;
                temp->SetMapName(r.file.c_str());
                map = temp.get();
            }
            if (!map || !read_image(*map, t, l.image, pixels))
                return false;
            pixels -= l.image.pixels.size();
        } else if (r.kind >= SourceKind::spline) {
            auto* ref = draft ? GetCOREInterface()->GetINodeByHandle(r.handle)
                              : pb.GetINode(layerNode, t, r.slot);
            if (!ref || ref == node || (draft && !can_reference(ref, &pb)))
                return false;
            if (r.kind == SourceKind::pivot) {
                auto p = mm(ref->GetNodeTM(t).GetTrans());
                l.guides.push_back({p, p});
            } else if (r.kind == SourceKind::spline) {
                if (!read_guide(ref, t, mm, l.guides))
                    return false;
            } else {
                auto* obj = ref->EvalWorldState(t).obj;
                if (!obj || obj->SuperClassID() != CAMERA_CLASS_ID)
                    return false;
                auto tm = ref->GetNodeTM(t);
                l.eye = mm(tm.GetTrans());
                l.forward = vector_mm(tm.GetRow(2), -1);
            }
        }
    }
    if (issue)
        *issue = 0;
    return stack.valid();
}

using CutDraft = tectonkit::editor::CutDraft;
CutDraft read_cuts(IParamBlock2& pb, TimeValue t) {
    CutDraft draft;
    auto& openings = draft.settings;
    openings.border = pb.GetFloat(borderMM, t);
    openings.clearance = pb.GetFloat(revealMM, t);
    for (int i = 0; i < tectonkit::Openings::capacity; ++i) {
        auto kind = pb.GetInt(openingType, t, i);
        if (!kind)
            continue;
        auto& cut = openings.cuts.emplace_back();
        cut.kind = tectonkit::CutKind(kind);
        cut.u = pb.GetFloat(openingU, t, i);
        cut.v = pb.GetFloat(openingV, t, i);
        cut.width = pb.GetFloat(openingWidth, t, i);
        cut.height = pb.GetFloat(openingHeight, t, i);
        auto* node = pb.GetINode(openingNode, t, i);
        draft.nodes.push_back(node ? tectonkit::editor::Node{node->GetHandle(), node->GetName()}
                                   : tectonkit::editor::Node{});
    }
    return draft;
}
bool read_profile(INode* ref, TimeValue t, double scale, tectonkit::planar::Ring& ring) {
    if (!ref)
        return false;
    auto* obj = ref->EvalWorldState(t).obj;
    if (!obj || obj->SuperClassID() != SHAPE_CLASS_ID)
        return false;
    tectonkit::PathSettings path;
    path.tolerance = 1;
    tectonkit::planar::Boundary rings;
    double z{};
    if (!extract_route(*static_cast<ShapeObject*>(obj), t, scale, rings, z, 0, path) ||
        !path.closed || rings.front().size() > tectonkit::planar::max_points)
        return false;
    ring = std::move(rings.front());
    return true;
}
// Automatic refinements share one host redraw per short burst. The timer owns
// no modifier or scene pointer. Manual refreshes remain synchronous.
std::atomic<int> autoRequests{0}, autoRedraws{0};
std::atomic<bool> closing{false};
bool redrawPending = false; // Qt application thread only
void requestRedraw() {
    ++autoRequests;
    if (redrawPending || closing)
        return;
    QTimer::singleShot(8, QCoreApplication::instance(), [] {
        redrawPending = false;
        if (closing)
            return;
        try {
            auto* ip = GetCOREInterface();
            ++autoRedraws;
            ip->RedrawViews(ip->GetTime());
        } catch (...) {
        }
    });
    redrawPending = true;
}
class PatternMod final : public Modifier {
    IParamBlock2* block = nullptr;
    void SetReference(int i, RefTargetHandle ref) override {
        if (i == 0)
            block = static_cast<IParamBlock2*>(ref);
    }
    RefResult NotifyRefChanged(const Interval&, RefTargetHandle target, PartID&, RefMessage msg,
                               BOOL) override {
        if (block && target == block && msg == REFMSG_CHANGE) {
            invalidatePreview();
            params.InvalidateUI(block->LastNotifyParamID());
        }
        return REF_SUCCEED;
    }

  public:
    // Only the UI thread touches controls. Nonnegative values count removed pieces.
    struct Input {
        tectonkit::planar::Boundary rings;
        tectonkit::PanelPattern options;
        unsigned handle;
        int axis;
        double z, scale;
        std::shared_ptr<const tectonkit::TargetMesh> surface;
        tectonkit::ConformSettings config;
        bool direct = false, projected = false;
    };
    std::atomic<std::shared_ptr<const Input>> input;
    std::atomic<int> status{waiting}, layerIssue{0};
    std::atomic<bool> directInput{false}, allowAll{false};
    std::atomic<unsigned long long> revision{1}, complete{0}, queued{0};
    std::atomic<std::shared_ptr<tectonkit::Refinement>> task;
    std::atomic<std::shared_ptr<tectonkit::nitrous::Counters>> display;
    std::atomic<int> stage{0};
    std::atomic<std::shared_ptr<tectonkit::Refinement>> checking;
    std::atomic<std::shared_ptr<const tectonkit::CollisionFrame>> checked;
    void stopCheck() {
        if (auto ticket = checking.exchange(nullptr))
            ticket->cancel();
    }
    void pollCheck(std::weak_ptr<tectonkit::Refinement> weak) {
        auto token = Animatable::GetHandleByAnim(this);
        QTimer::singleShot(30, QCoreApplication::instance(), [weak, token] {
            try {
                if (closing)
                    return;
                auto ticket = weak.lock();
                if (!ticket)
                    return;
                auto* anim = Animatable::GetAnimByHandle(token);
                if (!anim || anim->SuperClassID() != OSM_CLASS_ID ||
                    anim->ClassID() != patternClassId)
                    return;
                auto* mod = static_cast<PatternMod*>(anim);
                if (mod->checking.load() != ticket)
                    return;
                if (!ticket->ready()) {
                    mod->pollCheck(weak);
                    return;
                }
                auto expected = ticket;
                if (!mod->checking.compare_exchange_strong(expected, nullptr))
                    return;
                auto scene = mod->input.load();
                if (!scene || mod->status.load() < 0)
                    return;
                auto frame = ticket->take_scan(
                    {mod->revision.load(), scene->handle, GetCOREInterface()->GetTime()});
                if (!frame)
                    return;
                mod->publish(*scene, frame->trace);
                if (frame->complete)
                    mod->checked.store(frame);
                requestRedraw();
            } catch (...) {
            }
        });
    }
    void stopTask() {
        stopCheck();
        if (auto job = task.exchange(nullptr))
            job->cancel();
        stage = 0;
    }
    void invalidatePreview() {
        ++revision;
        wire.store(nullptr);
        gizmo.store(nullptr);
        stopTask();
    }
    ~PatternMod() override { stopTask(); }
    void NotifyInputChanged(const Interval& interval, PartID part, RefMessage msg,
                            ModContext* context) override {
        if (msg == REFMSG_CHANGE)
            invalidatePreview();
        Modifier::NotifyInputChanged(interval, part, msg, context);
    }
    bool refine(unsigned long long version, bool automatic = false) {
        if (!block || version != revision || complete == version || baking.load() ||
            TestAFlag(A_PLUGIN1))
            return false;
        auto t = GetCOREInterface()->GetTime();
        if (block->GetInt(viewportQuality, t) != 3 || block->GetInt(pauseGeneration, t))
            return false;
        complete = version;
        NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
        if (automatic)
            requestRedraw();
        else
            GetCOREInterface()->RedrawViews(t);
        return true;
    }
    void schedule(unsigned long long version, int delay = 350) {
        if (queued.exchange(version) == version)
            return;
        auto token = Animatable::GetHandleByAnim(this);
        QTimer::singleShot(delay, QCoreApplication::instance(), [token, version] {
            try {
                if (closing)
                    return;
                auto* anim = Animatable::GetAnimByHandle(token);
                if (!anim || anim->SuperClassID() != OSM_CLASS_ID ||
                    anim->ClassID() != patternClassId)
                    return;
                auto* mod = static_cast<PatternMod*>(anim);
                auto expected = version;
                if (mod->queued.compare_exchange_strong(expected, 0) && mod->revision == version &&
                    mod->complete != version) {
                    auto pending = mod->task.load();
                    if (pending && !pending->ready())
                        mod->schedule(version, 40);
                    else
                        mod->refine(version, true);
                }
            } catch (...) {
            }
        });
    }
    std::atomic<std::shared_ptr<const tectonkit::PanelCache>> panels;
    std::atomic<std::shared_ptr<ConversionCache>> converted;
    std::atomic<int> fieldReuse{0}, pagesReused{0}, sweptReuse{0};
    std::atomic<std::shared_ptr<const tectonkit::SweepCache>> swept;
    std::atomic<int> meshCacheKB{0}, reusedVertices{0}, reusedFaces{0};
    std::atomic<int> generationUS{0}, conversionUS{0};
    std::atomic<int> workers{0}, built{0}, reused{0}, memoryKB{0}, detailMode{0};
    std::atomic<unsigned> baking{0};
    std::atomic<std::shared_ptr<const tectonkit::Instances>> preparedInstances;
    std::atomic<std::shared_ptr<tectonkit::nitrous::Cache>> gpu;
    void releaseCaches() {
        auto old = gpu.exchange(nullptr);
        stopTask();
        clearCacheData();
        if (old) {
            display.store(nullptr);
            NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
        }
    }
    void clearCacheData() {
        checked.store(nullptr);
        converted.store(nullptr);
        meshCacheKB = 0;
        panels.store(nullptr);
        swept.store(nullptr);
        projectionCache.store(nullptr);
        distances.store(nullptr);
        memoryKB = 0;
    }
    std::atomic<std::shared_ptr<tectonkit::ProjectionCache>> projectionCache;
    std::atomic<std::shared_ptr<const tectonkit::ProjectionReport>> projection;
    struct Stroke {
        Point3 a, b, color;
    };
    struct Overlay {
        unsigned handle;
        TimeValue frame{};
        int pairs, self, reused, edges;
        std::vector<Stroke> lines;
    };
    std::atomic<std::shared_ptr<const Overlay>> overlay, wire, gizmo;
    std::atomic<int> wireDraws{0}, selectionDraws{0};
    static Point3 localPoint(const Input& scene, tectonkit::Point p) {
        Point3 v(float(p.x / scene.scale), float(p.y / scene.scale),
                 float((p.z + scene.z) / scene.scale));
        return Point3(v[(3 - scene.axis) % 3], v[(4 - scene.axis) % 3], v[(5 - scene.axis) % 3]);
    }
    void drawTool(const Input& scene, TimeValue t, const tectonkit::editor::Handle* h) {
        if (!h)
            gizmo.store(nullptr);
        else {
            auto shape = std::make_shared<Overlay>();
            shape->handle = scene.handle;
            shape->frame = t;
            auto* node = GetCOREInterface()->GetINodeByHandle(scene.handle);
            if (!node)
                return;
            auto inverse = Inverse(node->GetObjTMBeforeWSM(t));
            auto pos = [&](double a, double r) {
                double u = r * std::cos(a), v = r * std::sin(a);
                auto p = h->restore({h->center.x + u, h->center.y + v,
                                     h->center.z + h->slopeU * u + h->slopeV * v});
                return h->world ? Point3(float(p.x / scene.scale), float(p.y / scene.scale),
                                         float(p.z / scene.scale)) *
                                      inverse
                                : localPoint(scene, p);
            };
            constexpr double rad = 3.141592653589793 / 180;
            Point3 gold(1.f, .65f, .2f), cyan(.1f, 1.f, .85f);
            auto ring = [&](double radius, Point3 color) {
                for (int i = 0; i < 72; ++i)
                    shape->lines.push_back(
                        {pos(5 * i * rad, radius), pos(5 * (i + 1) * rad, radius), color});
            };
            if (h->falloff) {
                ring(h->threshold(h->low), Point3(1.f, .42f, .1f));
                ring(h->threshold(h->high), Point3(.25f, .65f, 1.f));
            } else
                ring(h->radius, gold);
            for (int i = 0; i < 2; ++i)
                shape->lines.push_back({pos(i * 90 * rad, -.35 * h->radius),
                                        pos(i * 90 * rad, .35 * h->radius), cyan});
            shape->lines.push_back({pos(0, 0), pos(h->angle * rad, h->radius), gold});
            gizmo.store(shape);
        }
        GetCOREInterface()->RedrawViews(GetCOREInterface()->GetTime());
    }
    void clearDraft() {
        if (wire.exchange(nullptr))
            GetCOREInterface()->RedrawViews(GetCOREInterface()->GetTime());
    }
    void showDraft(const Input& scene, TimeValue t, const tectonkit::PatternGeometry* f) {
        if (!f) {
            return clearDraft();
        } else {
            auto draft = std::make_shared<Overlay>();
            draft->handle = scene.handle;
            draft->frame = t;
            const auto count = f->mesh.triangles.size();
            constexpr std::size_t budget = 8192;
            auto step = 1 + count * 3 / budget;
            draft->lines.reserve(std::min(budget, 3 * count));
            for (std::size_t i = 0; i < count; i += step) {
                auto tri = f->mesh.triangles[i];
                for (int j = 0; j < 3 && draft->lines.size() < budget; ++j)
                    if (f->visible[i] & (1 << j))
                        draft->lines.push_back(
                            {localPoint(scene, f->mesh.vertices[tri[j]]),
                             localPoint(scene, f->mesh.vertices[tri[(j + 1) % 3]]),
                             Point3(.12f, .94f, .88f)});
            }
            wireDraws = 0;
            wire.store(draft);
        }
        GetCOREInterface()->RedrawViews(GetCOREInterface()->GetTime());
    }
    std::atomic<std::shared_ptr<tectonkit::DistanceCache>> distances;
    std::atomic<int> hits{0};
    int Display(TimeValue t, INode* node, ViewExp* view, int, ModContext*) override try {
        auto draft = wire.load();
        auto snapshot = draft && draft->frame == t && node && node->GetHandle() == draft->handle
                            ? draft
                            : overlay.load();
        auto tool = gizmo.load();
        if (!node || !view || !view->IsAlive())
            return 0;
        auto* gw = view->getGW();
        if (!gw)
            return 0;
        auto saved = gw->getRndLimits();
        gw->setTransform(node->GetObjTMBeforeWSM(t));
        gw->setRndLimits(saved & ~(GW_ILLUM | GW_Z_BUFFER));
        bool drew = false;
        for (auto& part : {snapshot, tool}) {
            if (!part || part->handle != node->GetHandle() || (part == tool && part->frame != t))
                continue;
            for (auto& line : part->lines) {
                gw->setColor(LINE_COLOR, line.color.x, line.color.y, line.color.z);
                Point3 points[3]{line.a, line.b, line.a};
                gw->polyline(2, points, nullptr, FALSE, nullptr);
            }
            if (part == draft)
                ++wireDraws;
            drew = true;
        }
        gw->setRndLimits(saved);
        return drew;
    } catch (...) {
        return 0;
    }
    void GetWorldBoundBox(TimeValue t, INode* node, ViewExp*, Box3& box, ModContext*) override try {
        box.Init();
        if (!node)
            return;
        auto tm = node->GetObjTMBeforeWSM(t);
        auto draft = wire.load(), tool = gizmo.load();
        auto snapshot = draft && draft->frame == t && draft->handle == node->GetHandle()
                            ? draft
                            : overlay.load();
        for (auto& part : {snapshot, tool}) {
            if (!part || part->handle != node->GetHandle() || (part == tool && part->frame != t))
                continue;
            for (auto& line : part->lines) {
                box += line.a * tm;
                box += line.b * tm;
            }
        }
    } catch (...) {
        box.Init();
    }
    void publish(const Input& scene, const tectonkit::Inspection& trace) {
        using namespace tectonkit;
        auto result = std::make_shared<Overlay>();
        result->handle = scene.handle;
        result->reused = int(trace.reused_panels);
        result->edges = int(trace.conflict_edges.size());
        result->self = trace.incomplete ? -2 : int(trace.self_intersections);
        result->pairs = trace.incomplete ? -2 : int(trace.pairs);
        auto point = [&](Point p) { return localPoint(scene, p); };
        Point3 gold(1.f, .72f, .24f);
        for (auto& edge : trace.conflict_edges)
            result->lines.push_back({point(edge.a), point(edge.b), Point3(1.f, .1f, .05f)});
        if (trace.layer)
            for (auto& ring : scene.rings)
                for (std::size_t i = 0;
                     i + (scene.options.path.enabled && !scene.options.path.closed ? 1 : 0) <
                     ring.size();
                     ++i) {
                    auto a = ring[i], b = ring[(i + 1) % ring.size()];
                    result->lines.push_back({point({a.x, a.y, 0}), point({b.x, b.y, 0}), gold});
                }
        for (auto& line : trace.guides)
            result->lines.push_back({point(line.a), point(line.b), Point3(.3f, 1.f, .9f)});
        double size = .08 * std::min(scene.options.width_mm, scene.options.depth_mm);
        if (auto report = projection.load()) {
            for (auto p : report->problem_folds) {
                if (result->lines.size() + 3 > 8192)
                    break;
                Point3 amber(1.f, .55f, .05f);
                result->lines.push_back(
                    {point({p.x - size, p.y, p.z}), point({p.x + size, p.y, p.z}), amber});
                result->lines.push_back(
                    {point({p.x, p.y - size, p.z}), point({p.x, p.y + size, p.z}), amber});
                result->lines.push_back(
                    {point({p.x, p.y, p.z - size}), point({p.x, p.y, p.z + size}), amber});
            }
            for (auto& mark : report->marks) {
                if (result->lines.size() + 3 > 8192)
                    break;
                auto color = mark.state == Coverage::placed    ? Point3(.1f, 1.f, .4f)
                             : mark.state == Coverage::missed  ? Point3(1.f, .1f, .1f)
                             : mark.state == Coverage::distant ? Point3(1.f, .65f, .05f)
                                                               : Point3(1.f, .2f, 1.f);
                auto p = mark.hit;
                if (mark.base != mark.hit)
                    result->lines.push_back({point(mark.base), point(p), color});
                result->lines.push_back({point({p.x - size, p.y - size, p.z}),
                                         point({p.x + size, p.y + size, p.z}), color});
                result->lines.push_back({point({p.x - size, p.y + size, p.z}),
                                         point({p.x + size, p.y - size, p.z}), color});
            }
        }
        for (auto& probe : trace.probes) {
            if (result->lines.size() >= 8192)
                break;
            auto p = probe.center;
            if (!probe.conflict && probe.reading.state == SampleState::inactive)
                continue;
            float w = float(probe.reading.weight);
            Point3 color = probe.conflict ? Point3(1.f, 0.f, .1f)
                           : probe.reading.state == SampleState::applied
                               ? Point3(w, 1 - std::abs(2 * w - 1), 1 - w)
                           : probe.reading.state == SampleState::rejected
                               ? Point3(1.f, .4f, .7f)
                               : Point3(.55f, .55f, .55f);
            result->lines.push_back(
                {point({p.x - size, p.y, p.z}), point({p.x + size, p.y, p.z}), color});
            result->lines.push_back(
                {point({p.x, p.y - size, p.z}), point({p.x, p.y + size, p.z}), color});
        }
        overlay.store(result);
    }
    PatternMod() { descriptor.MakeAutoParamBlocks(this); }
    void DeleteThis() override { delete this; }
    void GetClassName(MSTR& s, bool) const override { s = patternName; }
    const MCHAR* GetObjectName(bool) const override { return patternName; }
    Class_ID ClassID() override { return patternClassId; }
    Class_ID InputType() override { return defObjectClassID; }
    CreateMouseCallBack* GetCreateMouseCallBack() override { return nullptr; }
    ChannelMask ChannelsUsed() override {
        return GEOM_CHANNEL | TOPO_CHANNEL | SELECT_CHANNEL | SUBSEL_TYPE_CHANNEL;
    }
    ChannelMask ChannelsChanged() override { return ALL_CHANNELS; }
    BOOL ChangeTopology() override { return TRUE; }
    int NumRefs() override { return 1; }
    RefTargetHandle GetReference(int i) override { return i == 0 ? block : nullptr; }
    int NumSubs() override { return 1; }
    Animatable* SubAnim(int i) override { return GetReference(i); }
    MSTR SubAnimName(int, bool) override { return MSTR(L"Pattern Settings"); }
    int NumParamBlocks() override { return 1; }
    IParamBlock2* GetParamBlock(int i) override { return i == 0 ? block : nullptr; }
    IParamBlock2* GetParamBlockByID(BlockID id) override { return id == 0 ? block : nullptr; }
    void BeginEditParams(IObjParam* ip, ULONG flags, Animatable* prev) override {
        descriptor.BeginEditParams(ip, this, flags, prev);
        auto t = ip->GetTime();
        NotifyDependents(Interval(t, t), PART_ALL, REFMSG_BEGIN_EDIT);
        NotifyDependents(Interval(t, t), PART_ALL, REFMSG_MOD_DISPLAY_ON);
        SetAFlag(A_MOD_BEING_EDITED);
    }
    void EndEditParams(IObjParam* ip, ULONG flags, Animatable* next) override {
        ClearAFlag(A_MOD_BEING_EDITED);
        auto t = ip->GetTime();
        NotifyDependents(Interval(t, t), PART_ALL, REFMSG_END_EDIT);
        NotifyDependents(Interval(t, t), PART_ALL, REFMSG_MOD_DISPLAY_OFF);
        descriptor.EndEditParams(ip, this, flags, next);
    }
    RefTargetHandle Clone(RemapDir& remap) override {
        PatternMod* copy = nullptr;
        try {
            copy = new PatternMod();
            copy->ReplaceReference(0, remap.CloneRef(block));
            BaseClone(this, copy, remap);
            return copy;
        } catch (...) {
            if (copy)
                copy->DeleteMe();
            return nullptr;
        }
    }
    int RenderBegin(TimeValue t, ULONG) override {
        stopTask();
        SetAFlag(A_PLUGIN1);
        if (block && (block->GetInt(viewportDraft, t) || block->GetInt(viewportQuality, t) ||
                      block->GetInt(pauseGeneration, t)))
            NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
        return 0;
    }
    int RenderEnd(TimeValue t) override {
        ClearAFlag(A_PLUGIN1);
        if (block && (block->GetInt(viewportDraft, t) || block->GetInt(viewportQuality, t) ||
                      block->GetInt(pauseGeneration, t)))
            NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
        return 0;
    }
    Interval LocalValidity(TimeValue t) override {
        if (!block || TestAFlag(A_MOD_BEING_EDITED))
            return NEVER;
        Interval valid = FOREVER;
        block->GetValidity(t, valid);
        return valid;
    }
    void ModifyObject(TimeValue t, ModContext& context, ObjectState* os, INode* node) override try {
        hits = 0;
        workers = 0;
        built = 0;
        reused = 0;
        reusedVertices = 0;
        sweptReuse = 0;
        pagesReused = 0;
        fieldReuse = 0;
        reusedFaces = 0;
        detailMode = 0;
        projection.store(nullptr);
        overlay.store(nullptr);
        stopCheck();
        input.store(nullptr);
        layerIssue = 0;
        status = evaluate(t, os, context, node);
    } catch (...) {
        status = failure;
    }

  private:
    int evaluate(TimeValue t, ObjectState* os, ModContext& context, INode* node) {
        if (!block || !os || !os->obj)
            return source;
        const bool bake = baking.load() != 0;
        const bool interactive = !TestAFlag(A_PLUGIN1) && !bake;
        if (interactive && block->GetInt(pauseGeneration, t))
            return cancel_error;
        const bool resolve = block->GetInt(resolvePanels, t) != 0;
        const bool check = resolve || block->GetInt(checkPanels, t);
        if (!check)
            checked.store(nullptr);
        int quality = interactive && !check ? block->GetInt(viewportQuality, t) : 0;
        auto version = revision.load();
        auto* app = QCoreApplication::instance();
        bool progressive =
            quality == 3 && complete != version && app && QThread::currentThread() == app->thread();
        int maxBoxes = std::clamp(block->GetInt(proxyLimit, t), 1, 20000);
        bool nitrous = quality == 4;
        bool draft =
            interactive && !check && !nitrous && (block->GetInt(viewportDraft, t) || quality == 2);
        if (interactive) {
            display.store(nullptr);
            if (!nitrous)
                gpu.store(nullptr);
        }
        bool direct = os->obj->SuperClassID() != SHAPE_CLASS_ID;
        directInput = direct;
        if (direct && os->obj->SuperClassID() != GEOMOBJECT_CLASS_ID)
            return source;
        bool project = direct || block->GetInt(projectOn, t);
        bool showProjection = project && block->GetInt(projectGuides, t);
        Interval valid = os->obj->ChannelValidity(t, GEOM_CHAN_NUM);
        valid &= os->obj->ChannelValidity(t, TOPO_CHAN_NUM);
        float w{}, d{}, h{}, g{}, u{}, v{}, cut{};
        int axis{};
        int offset{}, id{};
        tectonkit::Distribution dist;
        if (!block->GetValue(width, t, w, valid) || !block->GetValue(depth, t, d, valid) ||
            !block->GetValue(thickness, t, h, valid) || !block->GetValue(gap, t, g, valid) ||
            !block->GetValue(stagger, t, offset, valid) ||
            !block->GetValue(origin_u, t, u, valid) || !block->GetValue(origin_v, t, v, valid) ||
            !block->GetValue(min_cut, t, cut, valid) || !block->GetValue(plane, t, axis, valid) ||
            !block->GetValue(pattern_id, t, id, valid) ||
            !block->GetValue(seed_id, t, dist.seed, valid) ||
            !block->GetValue(density_id, t, dist.density_percent, valid) ||
            !block->GetValue(variation_id, t, dist.height_variation_percent, valid) || axis < 0 ||
            axis > 2)
            return dimensions;
        if (w < 1 || d < 1 || h < 1 || g > 1000)
            return dimensions;
        const double scale = GetSystemUnitScale(UNITS_MILLIMETERS);
        if (!(std::isfinite(scale) && scale > 0))
            return dimensions;
        double z{};
        tectonkit::planar::Boundary rings;
        auto settings = read_path(*block, t);
        if (direct)
            settings.enabled = false;
        if (settings.enabled && project)
            return target_error;
        if (draft)
            settings.tolerance = std::max(settings.tolerance, 2.);
        tectonkit::TargetMesh target;
        if (direct) {
            valid &= os->obj->ChannelValidity(t, SELECT_CHAN_NUM);
            if (!read_target(nullptr, nullptr, t, axis, 0, scale, target, os->obj))
                return target_error;
            double l = 1e30, b = 1e30, r = -1e30, top = -1e30;
            for (auto vertex : target.mesh.vertices) {
                l = std::min(l, vertex.x);
                r = std::max(r, vertex.x);
                b = std::min(b, vertex.y);
                top = std::max(top, vertex.y);
            }
            rings = {{{l, b}, {r, b}, {r, top}, {l, top}}};
        } else if (settings.enabled) {
            if (!extract_route(*static_cast<ShapeObject*>(os->obj), t, scale, rings, z, axis,
                               settings))
                return path_error;
        } else if (!extract(*static_cast<ShapeObject*>(os->obj), t, scale, rings, z, axis))
            return source;
        dist.pattern = static_cast<tectonkit::PatternId>(id);
        tectonkit::PanelPattern options{w, d, h, g, offset != 0, u, v, cut, dist};
        options.path = settings;

        auto cuts = read_cuts(*block, t);
        for (size_t i = 0; i < cuts.settings.cuts.size(); ++i) {
            auto& opening = cuts.settings.cuts[i];
            if (opening.kind == tectonkit::CutKind::spline) {

                valid &= Interval(t, t);
                if (!read_profile(GetCOREInterface()->GetINodeByHandle(cuts.nodes[i].handle), t,
                                  scale, opening.profile))
                    return opening_error;
            }
        }
        options.openings = std::move(cuts.settings);
        if (dist.pattern == tectonkit::PatternId::herringbone && w < d)
            return board_error;
        if (dist.pattern == tectonkit::PatternId::motif) {
            tectonkit::designer::Design design;
            if (!tectonkit::designer::decode(block->GetStr(motifData, t), design))
                return motif_error;
            options.motif = std::move(design.motif);
        }
        options.edges = read_edges(*block, t);
        if (!options.edges.valid())
            return edge_error;
        options.surface = read_surface(*block, t);
        if (!options.surface.valid())
            return surface_error;
        options.repeat = read_repeat(*block, t);
        options.clip_after = block->GetInt(clipAfter, t) != 0;
        if (!options.repeat.valid())
            return repeat_error;
        options.angle_degrees = block->GetFloat(rotation_id, t, valid);
        auto* layers = layer_block(*block, t);
        if (!layers)
            return layer_error;
        if (layers != block)
            valid &= Interval(t, t);
        auto rows = read_rows(*layers, t);
        int index = 0;
        if (!node)
            node = GetNodeFromModContext(&context, index);
        auto snapshot = std::make_shared<Input>(
            Input{rings, options, node ? node->GetHandle() : 0u, axis, z, scale});
        snapshot->direct = direct;
        snapshot->projected = project;
        if (!project)
            input.store(snapshot);
        if (!rows.empty()) {
            int issue = 0;
            if (!snapshot_layers(*layers, t, node, axis, z, scale, rows, options.stack, false,
                                 &issue)) {
                layerIssue = issue;
                return layer_error;
            }
            for (auto& row : options.stack.rows)
                if (row.world || row.kind >= tectonkit::SourceKind::image)
                    valid &= Interval(t, t);
        }
        bool proxy = quality == 2;
        if (quality == 1) {
            double left = 1e30, right = -1e30, bottom = 1e30, top = -1e30;
            for (const auto& ring : rings)
                for (auto pt : ring) {
                    left = std::min(left, pt.x);
                    right = std::max(right, pt.x);
                    bottom = std::min(bottom, pt.y);
                    top = std::max(top, pt.y);
                }
            double estimate = options.path.enabled
                                  ? 2 * (right - left + top - bottom) * options.path.height
                                  : (right - left) * (top - bottom);
            if (dist.pattern == tectonkit::PatternId::motif)
                estimate *= double(options.motif.elements.size()) /
                            (options.motif.width * options.motif.depth);
            else
                estimate /= (double(w) + g) * (double(d) + g);
            proxy = estimate > maxBoxes;
            draft = draft || proxy || estimate > maxBoxes * .25;
        }
        detailMode = progressive ? 3 : proxy ? 2 : draft ? 1 : 0;
        if (draft) {
            options.path.tolerance = std::max(options.path.tolerance, 2.);
            options.edges = {};
            options.surface = {};
        }
        tectonkit::Execution run;
        run.workers = unsigned(std::clamp(block->GetInt(workerCount, t), 0, 4096));
        run.maximum = allowAll.load();
        if (progressive)
            run.preview_limit = std::size_t(maxBoxes);
        run.cache_limit =
            std::size_t(std::clamp(block->GetInt(panelCacheMB, t), 0, 128)) * 1024 * 1024;
        MEMORYSTATUSEX pressure{};
        pressure.dwLength = sizeof(pressure);
        if (GlobalMemoryStatusEx(&pressure))
            run.cache_limit = std::min<size_t>(run.cache_limit, pressure.ullAvailPhys / 32);
        if (!run.cache_limit)
            clearCacheData();
        if (!project)
            projectionCache.store(nullptr);
        run.cache = panels.load();
        run.sweeps = swept.load();
        if (interactive)
            run.poll = [next = ULONGLONG(0)]() mutable {
                auto now = GetTickCount64();
                if (now < next)
                    return false;
                next = now + 8;
                DWORD process = 0;
                GetWindowThreadProcessId(GetForegroundWindow(), &process);
                return process == GetCurrentProcessId() &&
                       (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
            };
        tectonkit::Inspection trace;
        trace.execution = &run;
        trace.layer = block->GetInt(guideSlot, t);
        // Each evaluation gets exclusive cache ownership, including concurrent render requests.
        bool spatial = options.stack.cost() != 0;
        auto previous = distances.exchange(nullptr);
        if (spatial && previous)
            trace.cache = std::move(*previous);
        trace.capture = check || trace.layer != 0 || proxy || bake || nitrous;
        const tectonkit::PreviewStamp stamp{version, snapshot->handle, t};
        bool eligible = quality == 3 && !showProjection && !trace.capture && stamp.owner &&
                        block->GetInt(background, t) && app &&
                        QThread::currentThread() == app->thread();
        auto* inspection = &trace;
        const auto generationStart = tectonkit::nitrous::Clock::now();
        tectonkit::PatternResult result;
        tectonkit::ConformSettings cfg;
        const auto* projectionTarget = project ? &target : nullptr;
        auto accept = [&](tectonkit::ProjectionReport* report) {
            if (eligible && !progressive) {
                if (auto job = task.exchange(nullptr)) {
                    bool accepted = job->matches(options, projectionTarget, cfg) &&
                                    job->take(stamp, rings, run, result, report);
                    if (!accepted)
                        job->cancel();
                    stage = accepted ? 2 : 0;
                    return accepted;
                }
            }
            return false;
        };
        if (project) {
            if (!direct)
                valid &= Interval(t, t);
            if (!direct &&
                !read_target(block->GetINode(projectNode, t), node, t, axis, z, scale, target))
                return target_error;
            cfg.selected = block->GetInt(projectSelected, t) != 0;
            cfg.exact = direct || block->GetInt(projectExact, t);
            cfg.adaptive = block->GetInt(projectAdaptive, t) != 0;
            cfg.tolerance = block->GetFloat(projectTolerance, t);
            cfg.diagnostics = showProjection;
            cfg.preserve = direct && block->GetInt(projectPreserve, t);
            cfg.deform = block->GetInt(projectMode, t) == 1;
            cfg.align = block->GetInt(projectAlign, t) != 0;
            cfg.smooth = block->GetInt(projectSmooth, t) != 0;
            cfg.distance = block->GetFloat(projectReach, t);
            cfg.offset = block->GetFloat(projectOffset, t);
            cfg.subdivisions = block->GetInt(projectSteps, t);
            snapshot->config = cfg;
            // Retain a bounded immutable input for the UI. Large targets stay evaluation-only.
            if (target.mesh.vertices.size() <= 250000 && target.mesh.triangles.size() <= 250000) {
                snapshot->surface = std::make_shared<tectonkit::TargetMesh>(std::move(target));
                projectionTarget = snapshot->surface.get();
            }
            input.store(snapshot);
            if (draft)
                cfg.subdivisions = 0;
            auto report = std::make_shared<tectonkit::ProjectionReport>();
            auto cache = projectionCache.exchange(nullptr);
            if (direct)
                rings.clear();
            if (!accept(report.get()))
                result = tectonkit::conform(rings, options, *projectionTarget, cfg, *report,
                                            64 * 1024 * 1024, inspection, &cache);
            if (run.cache_limit)
                projectionCache.store(std::move(cache));
            projection.store(report);
        } else {
            if (!accept(nullptr))
                result = tectonkit::generate_pattern(rings, options, 64 * 1024 * 1024, inspection);
        }
        if (spatial) {
            hits = int(trace.cache.hits);
            if (run.cache_limit)
                distances.store(std::make_shared<tectonkit::DistanceCache>(std::move(trace.cache)));
        }
        generationUS = tectonkit::nitrous::micros(generationStart);
        auto* data = std::get_if<tectonkit::PatternGeometry>(&result);
        if (progressive && !run.stats.sampled) {
            progressive = false;
            detailMode = draft ? 1 : 0;
        }
        bool deferred = false;
        if (check || showProjection ||
            (trace.layer && (data || (std::get_if<tectonkit::PatternError>(&result) &&
                                      std::get<tectonkit::PatternError>(result) ==
                                          tectonkit::PatternError::empty)))) {
            if (data && check) {
                const double gap = block->GetFloat(clearanceMM, t),
                             minimum = 1000. * block->GetFloat(minVolume, t);
                auto prior = checked.exchange(nullptr);
                auto bytes = data->mesh.vertices.size() * sizeof(tectonkit::Point) +
                             data->mesh.triangles.size() * sizeof(tectonkit::Triangle) +
                             trace.probes.size() * sizeof(tectonkit::Probe) +
                             trace.guides.size() * sizeof(tectonkit::GuideLine);
                bool retainCheck = interactive && !resolve &&
                                   bytes <= std::min<size_t>(run.cache_limit, 64u << 20);
                if (retainCheck && stamp.owner && block->GetInt(backgroundChecks, t) && app &&
                    QThread::currentThread() == app->thread() &&
                    GetCOREInterface()->GetTime() == t) {
                    try {
                        tectonkit::CollisionFrame frame;
                        frame.geometryResult.mesh = data->mesh;
                        frame.trace.probes = trace.probes;
                        frame.trace.guides = trace.guides;
                        frame.gap = gap;
                        frame.minimum = minimum;
                        if (auto job = tectonkit::start_scan(stamp, std::move(frame), prior)) {
                            checking.store(job);
                            pollCheck(job);
                            deferred = true;
                        }
                    } catch (...) {
                        stopCheck();
                    }
                }
                if (!deferred) {
                    trace.analyze(*data, 32000000, gap, minimum, resolve, true, 16u << 20,
                                  prior.get());
                    if (retainCheck && !trace.incomplete) {
                        try {
                            auto frame = std::make_shared<tectonkit::CollisionFrame>();
                            frame->geometryResult.mesh = data->mesh;
                            frame->trace.probes = trace.probes;
                            frame->gap = gap;
                            frame->minimum = minimum;
                            frame->complete = true;
                            checked.store(frame);
                        } catch (const std::bad_alloc&) {
                        }
                    }
                }
                if (resolve && !trace.compact(*data)) {
                    publish(*snapshot, trace);
                    return run.cancelled() ? cancel_error : size_limit;
                }
                if (resolve && data->mesh.triangles.empty()) {
                    publish(*snapshot, trace);
                    return empty;
                }
            } else if (data && trace.layer)
                trace.analyze(*data);
            if (!deferred)
                publish(*snapshot, trace);
        }
        if (!data) {
            auto* error = std::get_if<tectonkit::PatternError>(&result);
            if (progressive && error &&
                (*error == tectonkit::PatternError::empty ||
                 *error == tectonkit::PatternError::no_projection))
                schedule(version);
            return diagnose(result);
        }
        if (run.cancelled())
            return cancel_error;
        int resultStatus = diagnose(result);
        if (bake && node && node->GetHandle() == baking.load()) {
            auto plan = tectonkit::instances(*data, trace, 4096);
            if (auto* placed = std::get_if<tectonkit::Instances>(&plan))
                preparedInstances.store(std::make_shared<tectonkit::Instances>(std::move(*placed)));
        }
        if (proxy) {
            auto boxes = tectonkit::proxies(*data, trace, std::size_t(maxBoxes));
            if (!std::holds_alternative<tectonkit::PatternGeometry>(boxes))
                return conversion;
            *data = std::move(std::get<tectonkit::PatternGeometry>(boxes));
        }
        const auto destroy = [](TriObject* obj) { obj->DeleteThis(); };
        std::unique_ptr<TriObject, decltype(destroy)> output(nullptr, destroy);
        if (nitrous) {
            auto planStart = tectonkit::nitrous::Clock::now();
            auto boxes = tectonkit::proxies(*data, trace, std::size_t(maxBoxes));
            if (auto* simple = std::get_if<tectonkit::PatternGeometry>(&boxes)) {
                auto counters = std::make_shared<tectonkit::nitrous::Counters>();
                counters->profile = block->GetInt(profileGPU, t) != 0;
                auto buffers = gpu.load();
                if (!buffers) {
                    buffers = tectonkit::nitrous::make_cache();
                    gpu.store(buffers);
                }
                output.reset(tectonkit::nitrous::make_preview(
                    *data, trace, block->GetInt(detailBudget, t), *simple, scale, z, axis,
                    block->GetInt(lodPixels, t), counters, buffers));
                if (output) {
                    counters->planUS = tectonkit::nitrous::micros(planStart);
                    display.store(counters);
                    detailMode = 4;
                }
            }
        }
        if (!output)
            output.reset(CreateNewTriObject());
        auto convertStart = tectonkit::nitrous::Clock::now();
        std::shared_ptr<ConversionCache> stream;
        const bool retain =
            !resolve && interactive && run.cache_limit && !progressive && !proxy && !draft;
        if (retain) {
            meshCacheKB = 0;
            stream = ConversionCache::prepare(converted.exchange(nullptr), *data);
        }
        if (!output || !convert(*data, output->GetMesh(), scale, z, axis, stream.get(), &run))
            return run.cancelled() ? cancel_error : conversion;
        if (stream && version == revision) {
            reusedVertices = stream->reusedVertices;
            reusedFaces = stream->reusedFaces;
            meshCacheKB =
                int(ConversionCache::bytes(stream->vertices.size(), stream->faces.size()) / 1024);
            converted.store(std::move(stream));
        }
        conversionUS = tectonkit::nitrous::micros(convertStart);
        for (auto channel : {GEOM_CHAN_NUM, TOPO_CHAN_NUM, TEXMAP_CHAN_NUM, MTL_CHAN_NUM,
                             SELECT_CHAN_NUM, SUBSEL_TYPE_CHAN_NUM, DISP_ATTRIB_CHAN_NUM})
            output->SetChannelValidity(channel, valid);
        if (!data->normals.empty()) {
            int i = 0;
            while (i < output->NumXTCObjects() &&
                   output->GetXTCObject(i)->ExtensionID() != kTriObjNormalXTCID)
                ++i;
            if (i == output->NumXTCObjects())
                output->AddXTCObject(new TriObjectNormalXTC());
        }
        if (progressive && version == revision) {
            if (eligible) {
                auto old = task.load();
                if (!old || old->stamp != stamp || old->input != rings ||
                    !old->matches(options, projectionTarget, cfg)) {
                    stopTask();
                    auto job = tectonkit::start_refinement(
                        stamp, rings, options, run, projectionTarget, cfg,
                        project ? projectionCache.load() : nullptr);
                    if (job) {
                        task.store(job);
                        stage = 1;
                    }
                }
            }
            schedule(version);
        }
        output->UnlockObject();
        os->obj = output.release();
        sweptReuse = int(run.stats.sweeps_reused);
        swept.store(run.stats.retained ? std::move(run.sweeps) : nullptr);
        pagesReused = int(run.stats.merged_pages);
        fieldReuse = int(run.stats.field_reused);
        workers = int(run.stats.workers);
        built = int(run.stats.generated);
        reused = int(run.stats.reused);
        memoryKB = int((run.stats.retained + 1023) / 1024);
        panels.store(run.stats.retained ? std::move(run.cache) : nullptr);
        return resultStatus;
    }
};
void FeedbackAccessor::Set(PB2Value& value, ReferenceMaker* owner, ParamID id, int, TimeValue) {
    if (id == maximumPerformance && owner)
        static_cast<PatternMod*>(owner)->allowAll = (value.i != 0);
}
void FeedbackAccessor::Get(PB2Value& value, ReferenceMaker* owner, ParamID id, int, TimeValue time,
                           Interval& valid) {
    valid = Interval(time, time);
    auto* mod = static_cast<PatternMod*>(owner);
    if (id == asyncState)
        value.i = mod ? mod->stage.load() : 0;
    else if (id == stat_meshKB)
        value.i = mod ? mod->meshCacheKB.load() : 0;
    else if (id == stat_vertices)
        value.i = mod ? mod->reusedVertices.load() : 0;
    else if (id == stat_sweeps)
        value.i = mod ? mod->sweptReuse.load() : 0;
    else if (id == stat_pages)
        value.i = mod ? mod->pagesReused.load() : 0;
    else if (id == stat_fieldReuse)
        value.i = mod ? mod->fieldReuse.load() : 0;
    else if (id == stat_layerIssue)
        value.i = mod ? mod->layerIssue.load() : 0;
    else if (id == stat_autoRequests)
        value.i = autoRequests.load();
    else if (id == stat_autoRedraws)
        value.i = autoRedraws.load();
    else if (id == stat_totalConversion)
        value.i = int(ConversionCache::reserved.load() / 1024);
    else if (id == stat_faces)
        value.i = mod ? mod->reusedFaces.load() : 0;
    else if (id == stat_generationUS)
        value.i = mod ? mod->generationUS.load() : 0;
    else if (id == stat_ticks || id == stat_samples) {
        auto display = mod ? mod->display.load() : nullptr;
        auto query = display ? display->queries : nullptr;
        value.i = (!query || !query->enabled) ? 0
                  : id == stat_ticks          ? query->ticks.load()
                                              : query->samples.load();
    } else if (id == stat_conversionUS)
        value.i = mod ? mod->conversionUS.load() : 0;
    else if ((id >= wireCount && id <= detailMaps) || (id >= stat_planUS && id <= stat_materials)) {
        auto stats = mod ? mod->display.load() : nullptr;
        value.i = !stats                        ? 0
                  : id == lodState              ? stats->lod.load()
                  : id == uploadCount           ? stats->uploads.load()
                  : id == wireCount             ? stats->segments.load()
                  : id == residentCount         ? stats->uploaded.load()
                  : id == chunkCount            ? stats->chunks.load()
                  : id == reusedCount           ? stats->reused.load()
                  : id == culledCount           ? stats->culled.load()
                  : id == detailMemory          ? stats->detailKB.load()
                  : id == detailGroups          ? stats->detailGroups.load()
                  : id == detailBufferInstances ? stats->detailBufferInstances.load()
                  : id == detailUploads         ? stats->detailUploads.load()
                  : id == stat_planUS           ? stats->planUS.load()
                  : id == stat_wireUS           ? stats->wireUS.load()
                  : id == stat_detailUS         ? stats->detailUS.load()
                  : id == stat_viewUS           ? stats->viewUS.load()
                  : id == stat_streamHits       ? stats->streamHits.load()
                  : id == stat_streamWrites     ? stats->streamWrites.load()
                  : id == stat_streamKB         ? stats->streamKB.load()
                  : id == stat_items            ? stats->items.load()
                  : id == stat_packed           ? stats->packed.load()
                  : id == stat_materials        ? stats->materials.load()
                  : id == detailMaps            ? stats->uvMask.load()
                  : id == spanCount             ? stats->span.load()
                  : id == instanceCount         ? stats->instances.load()
                  : stats->calls                ? stats->calls->load()
                                                : 0;
    } else if (id == maximumPerformance) {
        value.i = mod && mod->allowAll.load();
    } else if (id >= usedWorkers && id <= displayDetail) {
        value.i = !mod                 ? 0
                  : id == usedWorkers  ? mod->workers.load()
                  : id == panelsBuilt  ? mod->built.load()
                  : id == panelsReused ? mod->reused.load()
                  : id == panelMemory  ? mod->memoryKB.load()
                                       : mod->detailMode.load();
    } else if (id == cornerSamples || id == cornerFallbacks || id == cornerError) {
        auto r = mod ? mod->projection.load() : nullptr;
        if (id == cornerError)
            value.f = r ? float(r->max_corner_error_mm) : 0.f;
        else
            value.i = r ? int(id == cornerSamples ? r->corner_samples : r->corner_fallbacks) : 0;
    } else if (id == stat_overlapA || id == stat_overlapB) {
        auto r = mod ? mod->projection.load() : nullptr;
        value.i = r ? int(id == stat_overlapA ? r->overlap_a : r->overlap_b) : 0;
    } else if (id == projectReused || id == projectRefined) {
        auto r = mod ? mod->projection.load() : nullptr;
        value.i = r ? (id == projectReused ? int(r->reused) : int(r->refined)) : 0;
    } else if (id >= projectFaces && id <= projectMultiple) {
        auto r = mod ? mod->projection.load() : nullptr;
        value.i = r ? int(id == projectFaces     ? r->faces
                          : id == projectIgnored ? r->ignored
                          : id == projectPlaced  ? r->placed
                          : id == projectMissed  ? r->missed
                          : id == projectDistant ? r->distant
                                                 : r->multiple)
                    : 0;
    } else if (id == guideCacheHits)
        value.i = mod ? mod->hits.load() : 0;
    else if (id == checkPending)
        value.i = mod && mod->checking.load() ? 1 : 0;
    else if (id == checkReuse || id == markedEdges) {
        auto s = mod ? mod->overlay.load() : nullptr;
        value.i = s ? (id == checkReuse ? s->reused : s->edges) : 0;
    } else if (id == groupDraws) {
        value.i = mod ? mod->selectionDraws.load() : 0;
    } else if (id == draftLines || id == draftDraws) {
        auto draft = mod ? mod->wire.load() : nullptr;
        value.i = draft ? (id == draftLines ? int(draft->lines.size()) : mod->wireDraws.load()) : 0;
    } else if (id == guideLines || id == overlapPairs || id == selfCount) {
        auto snapshot = mod ? mod->overlay.load() : nullptr;
        if (id == guideLines)
            value.i = snapshot ? int(snapshot->lines.size()) : 0;
        else
            value.i = snapshot ? (id == selfCount ? snapshot->self : snapshot->pairs) : -1;
    } else
        value.i = mod ? mod->status.load() : waiting;
}

tectonkit::PatternId current_pattern(IParamBlock2& pb) {
    tectonkit::Distribution dist;
    dist.pattern = static_cast<tectonkit::PatternId>(pb.GetInt(pattern_id));
    return dist.resolve(pb.GetInt(stagger) != 0);
}
template <class Edit> void edit_control(TimeValue t, const wchar_t* label, Edit edit) {
    const bool own = !theHold.Holding();
    if (own)
        theHold.Begin();
    try {
        const bool changed = edit() != FALSE;
        if (own) {
            if (changed)
                theHold.Accept(MSTR(label));
            else
                theHold.Cancel();
        }
    } catch (...) {
        if (own && theHold.Holding())
            theHold.Cancel();
        throw;
    }
    GetCOREInterface()->RedrawViews(t);
}

Point3 max_vector(tectonkit::Point p) { return {float(p.x), float(p.y), float(p.z)}; }
std::wstring bitmap_path(Texmap* map) {
    if (map && map->ClassID() == Class_ID(BMTEX_CLASS_ID, 0)) {
        if (auto* path = static_cast<BitmapTex*>(map)->GetMapName())
            return path;
    }
    return {};
}

bool apply_rows(IParamBlock2& pb, TimeValue t, const std::vector<Row>& rows) {
    using tectonkit::SourceKind;
    int order = 0;
    bool occupied[tectonkit::LayerStack::capacity]{};
    for (auto& r : rows) {
        int i = r.slot;
        occupied[i] = true;
        INode* ref = nullptr;
        if (r.kind >= SourceKind::spline && r.handle) {
            ref = GetCOREInterface()->GetINodeByHandle(r.handle);
            if (!ref || !can_reference(ref, &pb))
                return false;
        }
        if (pb.GetINode(layerNode, t, i) != ref && !pb.SetValue(layerNode, t, ref, i))
            return false;
        auto* map = pb.GetTexmap(layerMap, t, i);
        if (r.kind != SourceKind::image || r.file.empty()) {
            if (map && !pb.SetValue(layerMap, t, static_cast<Texmap*>(nullptr), i))
                return false;
        } else if (bitmap_path(map) != r.file) {
            auto* bitmap = NewDefaultBitmapTex();
            if (!bitmap)
                return false;
            bitmap->SetMapName(r.file.c_str());
            if (!pb.SetValue(layerMap, t, static_cast<Texmap*>(bitmap), i)) {
                bitmap->DeleteThis();
                return false;
            }
        }
        if (!(pb.SetValue(layerOrder, t, order++, i) &&
              pb.SetValue(layerType, t, static_cast<int>(r.kind), i) &&
              pb.SetValue(layerMuted, t, static_cast<int>(r.muted), i) &&
              pb.SetValue(layerSolo, t, static_cast<int>(r.solo), i) &&
              pb.SetValue(layerChance, t, static_cast<int>(r.chance), i) &&
              pb.SetValue(layerSeed, t, static_cast<int>(r.seed), i) &&
              pb.SetValue(layerWorld, t, static_cast<int>(r.world), i) &&
              pb.SetValue(layerProjection, t, static_cast<int>(r.projection), i) &&
              pb.SetValue(layerLow, t, static_cast<int>(r.low), i) &&
              pb.SetValue(layerHigh, t, static_cast<int>(r.high), i) &&
              pb.SetValue(layerCurve, t, static_cast<int>(r.curve), i) &&
              pb.SetValue(layerInvert, t, static_cast<int>(r.invert), i) &&
              pb.SetValue(layerLevel, t, static_cast<int>(r.level), i) &&
              pb.SetValue(layerSelection, t, static_cast<int>(r.selection), i) &&
              pb.SetValue(layerRadiusMM, t, static_cast<float>(r.radius), i) &&
              pb.SetValue(layerScale, t, max_vector(r.scale), i) &&
              pb.SetValue(layerMoveMM, t, max_vector(r.move), i) &&
              pb.SetValue(layerTurn, t, max_vector(r.turn), i)))
            return false;
    }
    for (int i = 0; i < tectonkit::LayerStack::capacity; ++i)
        if (!occupied[i] && pb.GetInt(layerType, t, i) != 0) {
            if (!pb.SetValue(layerType, t, 0, i) ||
                (pb.GetINode(layerNode, t, i) &&
                 !pb.SetValue(layerNode, t, static_cast<INode*>(nullptr), i)) ||
                (pb.GetTexmap(layerMap, t, i) &&
                 !pb.SetValue(layerMap, t, static_cast<Texmap*>(nullptr), i)))
                return false;
        }
    return true;
}

// Hold no raw scene pointers while Max is processing viewport input.
struct Target {
    AnimHandle owner;
    AnimHandle block;
    unsigned long long stamp{};
    TimeValue frame{};
    IParamBlock2* get() const {
        auto* a = Animatable::GetAnimByHandle(owner);
        if (!a || a->ClassID() != patternClassId)
            return nullptr;
        auto* mod = static_cast<PatternMod*>(a);
        if (stamp && (mod->revision.load() != stamp || GetCOREInterface()->GetTime() != frame))
            return nullptr;
        auto* pb = mod->GetParamBlock(0);
        return pb && Animatable::GetHandleByAnim(pb) == block ? pb : nullptr;
    }
};
bool write_repeat(IParamBlock2* pb, TimeValue t, const tectonkit::Repeat& repeat, bool clip) {
    if (!pb->SetValue(gapV, t, float(repeat.gap_v_mm)) ||
        !pb->SetValue(rowPercent, t, float(repeat.row_percent)) ||
        !pb->SetValue(fitPanels, t, int(repeat.fit)) ||
        !pb->SetValue(repeatCount, t, repeat.count) ||
        !pb->SetValue(repeatAxis, t, int(repeat.by)) ||
        !pb->SetValue(repeatPhase, t, repeat.phase) ||
        !pb->SetValue(repeatStepMM, t, max_vector(repeat.step)) ||
        !pb->SetValue(clipAfter, t, int(clip)))
        return false;
    for (int i = 0; i < repeat.capacity; ++i)
        if (!pb->SetValue(repeatExtraMM, t, max_vector(repeat.extra[i]), i) ||
            !pb->SetValue(repeatOmit, t, int(repeat.omit[i]), i))
            return false;
    return true;
}
bool write_configuration(IParamBlock2* pb, TimeValue t, const tectonkit::PanelPattern& g,
                         bool pattern, bool size, bool distribution) {
    const auto& dist = g.distribution;
    if (pattern) {
        auto id = dist.resolve(g.stagger);
        if (id == tectonkit::PatternId::motif) {
            auto text = tectonkit::designer::encode({L"Layout", g.motif});
            if (text.empty() || !pb->SetValue(motifData, t, text.c_str()))
                return false;
        }
        if (!pb->SetValue(pattern_id, t, int(id)) || !write_repeat(pb, t, g.repeat, g.clip_after))
            return false;
    }
    if (size &&
        (!pb->SetValue(width, t, float(g.width_mm)) || !pb->SetValue(depth, t, float(g.depth_mm)) ||
         !pb->SetValue(thickness, t, float(g.thickness_mm)) ||
         !pb->SetValue(gap, t, float(g.gap_mm)) ||
         !pb->SetValue(min_cut, t, float(g.minimum_cut_mm))))
        return false;
    return !distribution || (pb->SetValue(seed_id, t, dist.seed) &&
                             pb->SetValue(density_id, t, dist.density_percent) &&
                             pb->SetValue(variation_id, t, dist.height_variation_percent));
}
// A modifier's own Display callback stops when the user selects another object.
// Keep the group overlay alive only for the lifetime of this studio session.
struct SelectionDisplay final : ViewportDisplayCallback {
    std::vector<PatternMod::Stroke> lines;
    std::vector<Target> targets;
    TimeValue frame{};
    bool registered = false;

    void Display(TimeValue t, ViewExp* view, int) override try {
        if (t != frame || !view || !view->IsAlive() || lines.empty())
            return;
        for (auto& target : targets)
            if (!target.get())
                return;
        auto* gw = view->getGW();
        if (!gw)
            return;
        auto saved = gw->getRndLimits();
        auto tm = gw->getTransform();
        gw->setTransform(Matrix3{});
        gw->setRndLimits(saved & ~(GW_ILLUM | GW_Z_BUFFER));
        for (auto& line : lines) {
            gw->setColor(LINE_COLOR, line.color.x, line.color.y, line.color.z);
            Point3 points[]{line.a, line.b, line.a};
            gw->polyline(2, points, nullptr, FALSE, nullptr);
        }
        gw->setRndLimits(saved);
        gw->setTransform(tm);
        for (auto& target : targets)
            if (auto* pb = target.get())
                ++static_cast<PatternMod*>(pb->GetOwner())->selectionDraws;
    } catch (...) {
    }
    BOOL Foreground() override { return TRUE; }
    void GetViewportRect(TimeValue, ViewExp* view, Rect* rect) override {
        rect->SetEmpty();
        if (!view || !view->IsAlive() || !view->getGW())
            return;
        rect->operator+=(IPoint2(0, 0));
        rect->operator+=(IPoint2(view->getGW()->getWinSizeX(), view->getGW()->getWinSizeY()));
    }
    void clear() {
        lines.clear();
        for (auto& target : targets)
            if (auto* pb = Target{target.owner, target.block}.get())
                static_cast<PatternMod*>(pb->GetOwner())->selectionDraws = 0;
        targets.clear();
        if (registered) {
            auto* ip = GetCOREInterface();
            ip->UnRegisterViewportDisplayCallback(FALSE, this);
            registered = false;
            ip->RedrawViews(ip->GetTime());
        }
    }
    ~SelectionDisplay() override { clear(); }
};
// Store identities and values only while the modeless editor pumps Max messages.
struct LayoutGroup {
    SelectionDisplay display;
    struct Member {
        Target target;
        float u, v, angle;
        unsigned node = 0;
        double du = 0, dv = 0, turn = 0;
    };
    std::vector<Member> members;
    std::vector<std::pair<unsigned, AnimHandle>> bindings;
    tectonkit::editor::LayoutOptions settings;
    unsigned sourceHandle = 0;
    static PatternMod* top(INode* node) { return static_cast<PatternMod*>(top_pattern(node)); }
    INode* source() const { return GetCOREInterface()->GetINodeByHandle(sourceHandle); }
    std::wstring capture(int mode) try {
        display.clear();
        members.resize(1);
        bindings.clear();
        if (!mode)
            return {};
        auto* ip = GetCOREInterface();
        auto t = members.front().target.frame;
        auto count = ip->GetSelNodeCount();
        std::unordered_set<AnimHandle> seen{members.front().target.owner};
        int skipped = 0;
        for (int i = 0; i < count; ++i) {
            auto* node = ip->GetSelNode(i);
            auto* mod = top(node);
            if (!mod || !mod->GetParamBlock(0)) {
                ++skipped;
                continue;
            }
            if (mode == 3 || bindings.size() < 16)
                node->EvalWorldState(t);
            auto owner = Animatable::GetHandleByAnim(mod);
            bindings.emplace_back(node->GetHandle(), owner);
            if (!seen.insert(owner).second)
                continue;
            auto* pb = mod->GetParamBlock(0);
            members.push_back({{owner, Animatable::GetHandleByAnim(pb), mod->revision.load(), t},
                               pb->GetFloat(origin_u, t),
                               pb->GetFloat(origin_v, t),
                               pb->GetFloat(rotation_id, t),
                               node->GetHandle()});
        }
        if (members.size() == 1)
            return {};
        return std::to_wstring(members.size()) + L" modifiers including active. " +
               std::to_wstring(skipped) +
               L" skipped. Shared instances update together. Preview samples up to 16 objects.";
    } catch (...) {
        members.resize(1);
        bindings.clear();
        return {};
    }
    struct Plane {
        Point3 corner, u, v;
        double scale;
    };
    static bool planeFor(INode* node, PatternMod* mod, TimeValue t, Plane& planeData) {
        if (!node || !mod || top(node) != mod)
            return false;
        auto data = mod->input.load();
        if (!data || data->direct || data->projected || data->options.path.enabled ||
            data->rings.empty())
            return false;
        if (data->handle != node->GetHandle())
            return false;
        double x = 1e30, y = 1e30;
        for (auto& path : data->rings)
            for (auto p : path) {
                x = std::min(x, p.x);
                y = std::min(y, p.y);
            }
        auto tm = node->GetObjTMBeforeWSM(t);
        auto u = tm.GetRow(data->axis), v = tm.GetRow((data->axis + 1) % 3);
        double length = Length(u);
        if (!(length > 1e-6 && std::abs(Length(v) - length) < length * 1e-5 &&
              std::abs(DotProd(u, v)) < length * length * 1e-5))
            return false;
        planeData = {PatternMod::localPoint(*data, {x, y, 0}) * tm, Normalize(u), Normalize(v),
                     length / data->scale};
        return true;
    }
    bool align(const tectonkit::PanelPattern& g) {
        if (g.repeat.fit || members.size() < 2)
            return false;
        auto t = members.front().target.frame;
        Plane original;
        auto* active = members.front().target.get();
        if (!active || top(source()) != active->GetOwner() ||
            !planeFor(source(), top(source()), t, original))
            return false;
        // An instanced modifier has one origin. Distinct transforms require independent edits.
        std::unordered_set<AnimHandle> seen;
        for (auto [handle, owner] : bindings) {
            if (handle == sourceHandle)
                continue;
            if (owner == members.front().target.owner || !seen.insert(owner).second)
                return false;
        }
        constexpr double rad = 3.141592653589793 / 180;
        auto angle = (g.angle_degrees +
                      (g.distribution.pattern == tectonkit::PatternId::diagonal ? 45. : 0.)) *
                     rad;
        auto c = std::cos(angle), s = std::sin(angle);
        for (auto& m : members) {
            if (&m == &members.front())
                continue;
            auto* node = GetCOREInterface()->GetINodeByHandle(m.node);
            Plane dest;
            if (!planeFor(node, top(node), t, dest) ||
                std::abs(dest.scale / original.scale - 1) > 1e-5)
                return false;
            auto n = CrossProd(original.u, original.v);
            auto diff = original.corner - dest.corner;
            if (DotProd(n, CrossProd(dest.u, dest.v)) < .999999f ||
                std::abs(DotProd(n, diff)) > .05 * original.scale)
                return false;
            double x = DotProd(diff, original.u) / original.scale,
                   y = DotProd(diff, original.v) / original.scale;
            m.du = c * x + s * y;
            m.dv = c * y - s * x;
            m.turn = std::atan2(DotProd(original.u, dest.v), DotProd(original.u, dest.u)) / rad;
        }
        return true;
    }
    Member values(const Member& m, const tectonkit::PanelPattern& g) const {
        const auto& first = members.front();
        if (settings.mode == 3)
            return {m.target, float(g.origin_u_mm + m.du), float(g.origin_v_mm + m.dv),
                    float(g.angle_degrees + m.turn)};
        auto adjust = [&](double x, float current, float active) {
            return float(settings.mode == 2 ? double(current) + (x - active) : x);
        };
        return {m.target, adjust(g.origin_u_mm, m.u, first.u), adjust(g.origin_v_mm, m.v, first.v),
                adjust(g.angle_degrees, m.angle, first.angle)};
    }
    std::wstring validate(const tectonkit::PanelPattern& g) {
        if (theHold.Holding())
            return L"Finish the current Max edit before applying the layout.";
        for (auto [handle, owner] : bindings) {
            auto* mod = top(GetCOREInterface()->GetINodeByHandle(handle));
            if (!mod || Animatable::GetHandleByAnim(mod) != owner)
                return L"A captured stack changed. Capture the selection again.";
        }
        if (settings.mode == 3 && !align(g))
            return L"Alignment needs separate, equally scaled coplanar outlines with matching "
                   L"normals and Fit off.";
        for (const auto& m : members) {
            if (!m.target.get())
                return L"A modifier or frame changed. Reload or capture the selection again.";
            if (settings.layers == 1 && &m != &members.front()) {
                auto* board = source();
                auto* first = members.front().target.get();
                if (!first || !board || top(board) != first->GetOwner() ||
                    first->GetINode(layerSource, m.target.frame))
                    return L"Choose an active topmost pattern with local influence layers.";
                if (!can_reference(board, m.target.get()))
                    return L"Linking these layers would create a dependency cycle.";
            }
            if (&m != &members.front() && (settings.pattern || settings.size)) {
                auto* pb = m.target.get();
                auto id =
                    settings.pattern ? g.distribution.resolve(g.stagger) : current_pattern(*pb);
                auto w = settings.size ? g.width_mm : pb->GetFloat(width, m.target.frame);
                auto h = settings.size ? g.depth_mm : pb->GetFloat(depth, m.target.frame);
                if (id == tectonkit::PatternId::herringbone && w < h)
                    return L"Herringbone needs width at least equal to depth on every target.";
            }
            auto next = values(m, g);
            if (!(std::abs(next.u) <= 100000 && std::abs(next.v) <= 100000 &&
                  std::abs(next.angle) <= 360000))
                return L"An offset or rotation would exceed its range. Reduce the change.";
        }
        return {};
    }
    std::wstring problem;
    bool previewNode(unsigned handle, const Member& m, const tectonkit::PanelPattern& active) {
        auto* node = GetCOREInterface()->GetINodeByHandle(handle);
        auto missing = [&](const wchar_t* reason) {
            if (problem.empty())
                problem = (node ? std::wstring(node->GetName()) : L"Object") + L": " + reason;
            return false;
        };
        auto* pb = m.target.get();
        if (!node || !pb)
            return missing(L"missing node");
        auto* mod = static_cast<PatternMod*>(pb->GetOwner());
        auto input = mod->input.load();
        if (!input || input->rings.empty() || (input->projected && !input->surface))
            return missing(L"unavailable input");
        auto t = m.target.frame;
        auto& data = *input;
        double z = data.z;
        auto rings = data.rings;
        if (input->handle != handle) {
            // The most recent evaluation may belong to another instance.
            if (data.projected || data.options.path.enabled || top(node) != mod)
                return missing(L"instanced target");
            auto* stack = static_cast<IDerivedObject*>(node->GetObjectRef());
            auto os = stack->NumModifiers() == 1 && stack->GetObjRef() ? stack->GetObjRef()->Eval(t)
                                                                       : stack->Eval(t, 1);
            rings.clear();
            if (!os.obj || os.obj->SuperClassID() != SHAPE_CLASS_ID ||
                !extract(*static_cast<ShapeObject*>(os.obj), t, data.scale, rings, z, data.axis))
                return missing(L"unavailable outline");
        }
        auto g = data.options;
        bool first = &m == &members.front();
        auto next = values(m, active);
        g.origin_u_mm = next.u;
        g.origin_v_mm = next.v;
        g.angle_degrees = next.angle;
        if (first || settings.size) {
            g.width_mm = active.width_mm;
            g.depth_mm = active.depth_mm;
            g.gap_mm = active.gap_mm;
            g.thickness_mm = active.thickness_mm;
            g.minimum_cut_mm = active.minimum_cut_mm;
        }
        if (first || settings.pattern) {
            g.distribution.pattern = active.distribution.resolve(active.stagger);
            g.motif = active.motif;
            g.repeat = active.repeat;
            g.clip_after = active.clip_after;
        }
        if (first || settings.distribution) {
            g.distribution.seed = active.distribution.seed;
            g.distribution.density_percent = active.distribution.density_percent;
            g.distribution.height_variation_percent = active.distribution.height_variation_percent;
        }
        auto* dataBlock = layer_block(*pb, t);
        if (!first && settings.layers == 1)
            dataBlock = members.front().target.get();
        if (!first && settings.layers == 2)
            dataBlock = pb;
        if (!dataBlock || !snapshot_layers(*dataBlock, t, node, data.axis, z, data.scale,
                                           read_rows(*dataBlock, t), g.stack))
            return missing(L"unresolved layers");
        g.edges = {};
        g.surface = {};
        tectonkit::Inspection trace;
        tectonkit::Execution run;
        run.workers = 0;
        run.preview_limit = 128;
        run.cache_limit = 0;
        trace.execution = &run;
        constexpr std::size_t budget = 8 * 1024 * 1024;
        tectonkit::ProjectionReport report;
        if (data.direct)
            rings.clear();
        auto result = data.projected ? tectonkit::conform(rings, g, *data.surface, data.config,
                                                          report, budget, &trace)
                                     : tectonkit::generate_pattern(rings, g, budget, &trace);
        auto* geo = std::get_if<tectonkit::PatternGeometry>(&result);
        if (!geo)
            return missing(L"geometry unavailable");
        auto tm = node->GetObjTMBeforeWSM(t);
        auto world = [&](tectonkit::Point p) {
            p.z += z - data.z;
            return PatternMod::localPoint(data, p) * tm;
        };
        const auto start = display.lines.size();
        auto count = geo->mesh.triangles.size();
        auto step = 1 + count * 3 / 1024;
        for (std::size_t i = 0; i < count; i += step) {
            auto tri = geo->mesh.triangles[i];
            for (int j = 0; j < 3 && display.lines.size() < start + 1024; ++j)
                if (geo->visible[i] & (1 << j))
                    display.lines.push_back(
                        {world(geo->mesh.vertices[tri[j]]),
                         world(geo->mesh.vertices[tri[(j + 1) % 3]]),
                         first ? Point3(.12f, .94f, .88f) : Point3(1.f, .68f, .22f)});
        }
        if (display.lines.size() == start)
            return missing(L"empty mesh");
        display.targets.push_back(m.target);
        return true;
    }
    std::wstring preview(const tectonkit::PanelPattern& g,
                         tectonkit::editor::LayoutOptions options) try {
        display.clear();
        settings = options;
        if (!settings.mode || members.size() < 2)
            return {};
        auto error = validate(g);
        if (!error.empty())
            return error;
        display.frame = members.front().target.frame;
        problem.clear();
        std::size_t total = 1;
        previewNode(sourceHandle, members.front(), g);
        for (auto [handle, owner] : bindings) {
            if (handle == sourceHandle)
                continue;
            if (++total > 16)
                continue;
            for (const auto& m : members)
                if (m.target.owner == owner) {
                    previewNode(handle, m, g);
                    break;
                }
        }
        if (!display.lines.empty()) {
            auto* ip = GetCOREInterface();
            ip->RegisterViewportDisplayCallback(FALSE, &display);
            display.registered = true;
            ip->RedrawViews(display.frame);
        }
        return L"Viewport: " + std::to_wstring(display.targets.size()) + L" / " +
               std::to_wstring(total) + L" objects. Cyan reference, gold peers. " + problem;
    } catch (...) {
        display.clear();
        return L"Group preview unavailable.";
    }
    void apply(const tectonkit::PanelPattern& g) {
        if (theHold.Holding() || !validate(g).empty())
            return;
        auto t = members.front().target.frame;
        edit_control(t, L"Edit pattern layout", [&] {
            bool changed = false;
            for (auto& m : members) {
                // An earlier write in this hold may invalidate a linked peer's revision.
                auto* pb = Target{m.target.owner, m.target.block}.get();
                if (!pb)
                    return false;
                const bool active = &m == &members.front();
                if (!active && settings.layers) {
                    auto* master = settings.layers == 1 ? source() : nullptr;
                    if (settings.layers == 1 && !master)
                        return false;
                    if (pb->GetINode(layerSource, t) != master) {
                        if (!pb->SetValue(layerSource, t, master))
                            return false;
                        changed = true;
                    }
                }
                const bool pattern = active ? settings.loaded : settings.pattern;
                const bool size = active ? settings.loaded : settings.size;
                const bool distribution = active ? settings.loaded : settings.distribution;
                if (pattern || size || distribution) {
                    if (!write_configuration(pb, t, g, pattern, size, distribution))
                        return false;
                    changed = true;
                }
                auto next = values(m, g);
                auto set = [&](ParamID id, float old, float value) {
                    if (old == value)
                        return true;
                    changed = true;
                    return pb->SetValue(id, t, value) != FALSE;
                };
                if (!set(origin_u, m.u, next.u) || !set(origin_v, m.v, next.v) ||
                    !set(rotation_id, m.angle, next.angle))
                    return false;
            }
            return changed;
        });
    }
};
class ViewPick final : public PickModeCallback, public PickNodeCallback {
  public:
    Target target{};
    tectonkit::SourceKind kind{};
    QPointer<QDialog> window;
    std::function<void(tectonkit::editor::Node)> receive;
    BOOL Filter(INode* n) override try {
        auto* pb = target.get();
        if (!pb || !window || !n || !can_reference(n, pb))
            return FALSE;
        if (kind == tectonkit::SourceKind::pivot)
            return TRUE;
        auto* obj = n->EvalWorldState(GetCOREInterface()->GetTime()).obj;
        return obj && obj->SuperClassID() == SClass_ID(kind == tectonkit::SourceKind::camera
                                                           ? CAMERA_CLASS_ID
                                                           : SHAPE_CLASS_ID);
    } catch (...) {
        return FALSE;
    }
    PickNodeCallback* GetFilter() override { return this; }
    BOOL HitTest(IObjParam* ip, HWND wnd, ViewExp*, IPoint2 pt, int) override try {
        return ip->PickNode(wnd, pt, this) != nullptr;
    } catch (...) {
        return FALSE;
    }
    BOOL Pick(IObjParam*, ViewExp* view) override try {
        auto* n = view && view->IsAlive() ? view->GetClosestHit() : nullptr;
        if (!Filter(n) || !receive)
            return FALSE;
        tectonkit::editor::Node picked{n->GetHandle(), n->GetName()};
        QTimer::singleShot(0, window.data(), [fn = receive, picked] {
            try {
                fn(picked);
            } catch (...) {
            }
        });
        return TRUE;
    } catch (...) {
        return TRUE;
    }
    BOOL RightClick(IObjParam*, ViewExp*) override { return TRUE; }
    void ExitMode(IObjParam*) override {
        window.clear();
        receive = {};
    }
};
ViewPick picker;
tectonkit::editor::Pick pick_for(Target target) {
    return [target](tectonkit::SourceKind kind, auto receive) {
        auto* ip = GetCOREInterface();
        if (!target.get() || !tectonkit::editor::current)
            return;
        if (ip->GetCurPickMode() == &picker)
            ip->ClearPickMode();
        picker.target = target;
        picker.window = tectonkit::editor::current;
        picker.kind = kind;
        picker.receive = std::move(receive);
        ip->SetPickMode(&picker);
    };
}
bool capture_element(INode* node, TimeValue t, tectonkit::Element& element) try {
    if (!node)
        return false;
    auto* object = node->EvalWorldState(t).obj;
    if (!object || !object->CanConvertToType(triObjectClassID))
        return false;
    auto* tri = static_cast<TriObject*>(object->ConvertToType(t, triObjectClassID));
    if (!tri)
        return false;
    auto release = [](TriObject* p) { p->DeleteThis(); };
    std::unique_ptr<TriObject, decltype(release)> temporary(tri == object ? nullptr : tri, release);
    auto& mesh = tri->GetMesh();
    const auto nv = mesh.getNumVerts(), nf = mesh.getNumFaces();
    if (nv < 3 || nf < 1 || std::size_t(nv) > tectonkit::Motif::max_vertices ||
        std::size_t(nf) > tectonkit::Motif::max_faces)
        return false;
    tectonkit::Mesh result;
    std::vector<std::uint8_t> visibility;
    tectonkit::SurfaceData surface;
    for (int channel = 1;
         channel <= tectonkit::SurfaceSettings::channels && channel < mesh.getNumMaps();
         ++channel) {
        if (!mesh.mapSupport(channel))
            continue;
        const int count = mesh.getNumMapVerts(channel);
        auto* verts = mesh.mapVerts(channel);
        auto* faces = mesh.mapFaces(channel);
        if (!verts || !faces || count < 1 || count > 3 * nf || mesh.getNumMapFaces(channel) != nf)
            return false;
        for (int i = 0; i < count; ++i)
            surface.map(channel - 1).vertices.push_back(vector_mm(verts[i], 1));
        for (int i = 0; i < nf; ++i) {
            auto& indices = faces[i].t;
            surface.map(channel - 1).triangles.push_back({indices[0], indices[1], indices[2]});
        }
    }
    for (int i = 0; i < nv; ++i)
        result.vertices.push_back(vector_mm(mesh.verts[i], 1));
    for (int i = 0; i < nf; ++i) {
        auto& f = mesh.faces[i];
        surface.materials.push_back(f.getMatID());
        result.triangles.push_back({f.v[0], f.v[1], f.v[2]});
        visibility.push_back(static_cast<std::uint8_t>(
            (f.getEdgeVis(0) ? 1 : 0) | (f.getEdgeVis(1) ? 2 : 0) | (f.getEdgeVis(2) ? 4 : 0)));
    }
    if (!tectonkit::normalize_element(result))
        return false;
    static_cast<tectonkit::SurfaceData&>(element) = std::move(surface);
    element.mesh = std::move(result);
    element.visible = std::move(visibility);
    return true;
} catch (...) {
    return false;
}

std::vector<Row> layer_draft(IParamBlock2& pb, TimeValue t) {
    auto rows = read_rows(pb, t);
    for (auto& r : rows) {
        if (auto* sourceNode = pb.GetINode(layerNode, t, r.slot))
            r.handle = sourceNode->GetHandle();
        r.file = bitmap_path(pb.GetTexmap(layerMap, t, r.slot));
    }
    return rows;
}
std::wstring commit_layers(Target target, TimeValue t, const std::vector<Row>& draft) {
    try {
        auto* dest = target.get();
        if (!dest)
            return L"The modifier was removed. Cancel this draft.";
        if (theHold.Holding())
            return L"Finish the current 3ds Max edit and try OK again.";
        for (auto& row : draft) {
            if (row.kind >= tectonkit::SourceKind::spline && row.handle) {
                auto* n = GetCOREInterface()->GetINodeByHandle(row.handle);
                if (!n)
                    return L"Source was deleted. Pick a replacement.";
                if (!can_reference(n, dest))
                    return L"This source depends on the modifier. Pick another node.";
            }
        }
        bool ok = false;
        edit_control(t, L"Edit influence layers", [&] { return ok = apply_rows(*dest, t, draft); });
        if (!ok)
            return L"Max rejected a layer setting. The edit was rolled back.";
        return {};
    } catch (...) {
        return L"Could not save layers. Check source nodes and maps.";
    }
}
// The same host-thread snapshot path is available to noninteractive authoring tools.
// FP copies TYPE_STRING into the script value. Keep the buffer alive across the return.
class MotifTools final : public FPStaticInterface {
    std::wstring encoded;

  public:
    DECLARE_DESCRIPTOR(MotifTools)
    BEGIN_FUNCTION_MAP
    FN_1(0, TYPE_STRING, captureMotif, TYPE_INODE)
    FN_2(1, TYPE_BOOL, copyLayers, TYPE_REFTARG, TYPE_REFTARG)
    FN_1(2, TYPE_INT, bakeInstances, TYPE_INODE)
    FN_1(3, TYPE_BOOL, clearCaches, TYPE_REFTARG)
    FN_1(4, TYPE_BOOL, refinePreview, TYPE_REFTARG)
    END_FUNCTION_MAP
    BOOL refinePreview(RefTargetHandle owner) noexcept try {
        if (!owner || owner->ClassID() != patternClassId)
            return FALSE;
        auto* mod = static_cast<PatternMod*>(owner);
        return mod->refine(mod->revision.load());
    } catch (...) {
        return FALSE;
    }
    BOOL clearCaches(RefTargetHandle owner) noexcept try {
        if (!owner || owner->ClassID() != patternClassId)
            return FALSE;
        static_cast<PatternMod*>(owner)->releaseCaches();
        return TRUE;
    } catch (...) {
        return FALSE;
    }
    int bakeInstances(INode* source) noexcept try {
        if (!source || theHold.Holding())
            return 0;
        auto* obj = source->GetObjectRef();
        if (!obj || obj->SuperClassID() != GEN_DERIVOB_CLASS_ID)
            return 0;
        auto* stack = static_cast<IDerivedObject*>(obj);
        auto* first = stack->NumModifiers() ? stack->GetModifier(0) : nullptr;
        if (!first || first->ClassID() != patternClassId)
            return 0;
        auto* mod = static_cast<PatternMod*>(first);
        auto* ip = GetCOREInterface();
        auto t = ip->GetTime();
        if (mod->baking.load() || mod->TestAFlag(A_PLUGIN1))
            return 0;
        std::shared_ptr<const tectonkit::Instances> plan;
        std::shared_ptr<const PatternMod::Input> scene;
        {
            struct Reset {
                PatternMod* mod;
                ~Reset() {
                    mod->baking = 0;
                    mod->preparedInstances.store(nullptr);
                    mod->NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
                }
            } reset{mod};
            mod->baking = source->GetHandle();
            mod->NotifyDependents(FOREVER, PART_ALL, REFMSG_CHANGE);
            source->EvalWorldState(t);
            scene = mod->input.load();
            plan = mod->preparedInstances.exchange(nullptr);
            if (!scene || scene->handle != source->GetHandle() || !plan ||
                plan->placements.empty() || mod->status.load() < 0)
                return 0;
        }
        auto destroy = [](TriObject* p) { p->DeleteThis(); };
        std::vector<std::unique_ptr<TriObject, decltype(destroy)>> owned;
        std::vector<TriObject*> prototypes;
        for (auto& piece : plan->prototypes) {
            auto& tri = owned.emplace_back(CreateNewTriObject(), destroy);
            if (!tri || !convert(piece, tri->GetMesh(), scene->scale, 0, scene->axis))
                return 0;
            if (!piece.normals.empty())
                tri->AddXTCObject(new TriObjectNormalXTC());
            prototypes.push_back(tri.get());
        }
        auto tm = source->GetObjTMBeforeWSM(t);
        auto* material = source->GetMtl();
        theHold.Begin();
        try {
            for (auto& placement : plan->placements) {
                auto id = placement.prototype;
                auto* node = ip->CreateObjectNode(prototypes[id]);
                if (!node) {
                    theHold.Cancel();
                    return 0;
                }
                if (owned[id]) {
                    owned[id]->UnlockObject();
                    owned[id].release();
                }
                auto v = placement.translation;
                Point3 q(float(v.x / scene->scale), float(v.y / scene->scale),
                         float((v.z + scene->z) / scene->scale));
                int axis = scene->axis;
                auto tx = tm;
                tx.SetTrans(Point3(q[(3 - axis) % 3], q[(4 - axis) % 3], q[(5 - axis) % 3]) * tm);
                node->SetNodeTM(t, tx);
                MSTR name(L"Tecton Panel");
                ip->MakeNameUnique(name);
                node->SetName(name.data());
                node->SetMtl(material);
            }
            theHold.Accept(MSTR(L"Bake Tecton instances"));
        } catch (...) {
            if (theHold.Holding())
                theHold.Cancel();
            return 0;
        }
        ip->RedrawViews(t);
        return int(plan->placements.size());
    } catch (...) {
        return 0;
    }
    BOOL copyLayers(RefTargetHandle from, RefTargetHandle to) noexcept try {
        if (!from || !to || from->ClassID() != patternClassId || to->ClassID() != patternClassId)
            return FALSE;
        auto t = GetCOREInterface()->GetTime();
        auto* src = from->GetParamBlock(0);
        auto* dest = to->GetParamBlock(0);
        if (!src || !dest)
            return FALSE;
        auto* source = layer_block(*src, t);
        if (!source || dest->GetINode(layerSource, t))
            return false;
        auto rows = layer_draft(*source, t);
        Target target{Animatable::GetHandleByAnim(to), Animatable::GetHandleByAnim(dest)};
        return commit_layers(target, t, rows).empty();
    } catch (...) {
        return FALSE;
    }
    const MCHAR* captureMotif(INode* node) noexcept try {
        tectonkit::designer::Design design;
        auto& e = design.motif.elements.emplace_back();
        if (!capture_element(node, GetCOREInterface()->GetTime(), e))
            return L"";
        encoded = tectonkit::designer::encode(design);
        return encoded.c_str();
    } catch (...) {
        return L"";
    }
};
MotifTools motifTools(Interface_ID(0x739eb225, 0x36625321), L"TectonMotifs", 0, nullptr, FP_CORE, 0,
                      L"capture", 0, TYPE_STRING, 0, 1, L"source", 0, TYPE_INODE, 1, L"copyLayers",
                      0, TYPE_BOOL, 0, 2, L"source", 0, TYPE_REFTARG, L"target", 0, TYPE_REFTARG, 2,
                      L"bakeInstances", 0, TYPE_INT, 0, 1, L"source", 0, TYPE_INODE, 3,
                      L"clearCaches", 0, TYPE_BOOL, 0, 1, L"modifier", 0, TYPE_REFTARG, 4,
                      L"refinePreview", 0, TYPE_BOOL, 0, 1, L"modifier", 0, TYPE_REFTARG, p_end);

tectonkit::editor::Scene preview_scene(Target, IParamBlock2&, TimeValue,
                                       std::shared_ptr<unsigned long long> baseline = {});
void edit_motif(Target target, HWND hwnd, TimeValue t, IParamBlock2& pb) {
    tectonkit::designer::Design design;
    if (!tectonkit::designer::decode(pb.GetStr(motifData, t), design)) {
        auto& e = design.motif.elements.emplace_back();
        e.size = {pb.GetFloat(width, t), pb.GetFloat(depth, t), pb.GetFloat(thickness, t)};
        auto gapMM = pb.GetFloat(gap, t);
        design.motif.width = e.size.x + gapMM;
        design.motif.depth = e.size.y + gapMM;
        e.center = {e.size.x / 2, e.size.y / 2, 0};
    }
    auto capture = [&](unsigned handle, tectonkit::Element& element) {
        if (!target.get())
            return false;
        auto* node = GetCOREInterface()->GetINodeByHandle(handle);
        return node && can_reference(node, &pb) && capture_element(node, t, element);
    };
    wchar_t path[32768]{};
    auto length = GetModuleFileNameW(module, path, 32768);
    if (tectonkit::designer::edit(design, {}, capture, pb.GetInt(seed_id, t),
                                  std::wstring(path, length), pick_for(target),
                                  preview_scene(target, pb, t)) &&
        target.get()) {
        auto text = tectonkit::designer::encode(design);
        bool applied = false;
        if (!text.empty() && !theHold.Holding())
            edit_control(t, L"Apply custom pattern", [&] {
                return applied = pb.SetValue(motifData, t, text.c_str()) &&
                                 pb.SetValue(pattern_id, t, int(tectonkit::PatternId::motif));
            });
        if (!applied && IsWindow(hwnd))
            MessageBoxW(hwnd, L"Unable to apply pattern. Check preset size and finish other edits.",
                        patternName, MB_OK | MB_ICONWARNING);
    }
}
tectonkit::editor::Scene preview_scene(Target target, IParamBlock2& pb, TimeValue t,
                                       std::shared_ptr<unsigned long long> baseline) {
    tectonkit::editor::Scene scene;
    auto* owner = pb.GetOwner();
    if (!owner || owner->ClassID() != patternClassId)
        return scene;
    auto cache = static_cast<PatternMod*>(owner)->input.load();
    if (!cache)
        return scene;
    scene.direct = cache->direct;
    scene.projected = cache->projected;
    scene.target = cache->surface;
    scene.projection = cache->config;
    auto valid = [target, baseline, t]() {
        auto* pb = target.get();
        return pb && GetCOREInterface()->GetTime() == t &&
               (!baseline ||
                *baseline == static_cast<PatternMod*>(pb->GetOwner())->revision.load());
    };
    if ((target.stamp || baseline) && (!scene.projected || scene.target)) {
        scene.heatmap = [target, t, cache,
                         valid](const std::vector<tectonkit::editor::HeatStroke>& strokes) {
            if (!valid())
                return;
            auto* mod = static_cast<PatternMod*>(target.get()->GetOwner());
            auto draft = std::make_shared<PatternMod::Overlay>();
            draft->handle = cache->handle;
            draft->frame = t;
            for (const auto& line : strokes)
                draft->lines.push_back({PatternMod::localPoint(*cache, line.a),
                                        PatternMod::localPoint(*cache, line.b),
                                        max_vector(line.rgb)});
            mod->wireDraws = 0;
            mod->wire.store(draft);
            GetCOREInterface()->RedrawViews(t);
        };
        scene.viewport = [target, t, cache, valid](const tectonkit::PatternGeometry* f) noexcept {
            try {
                if (f && !valid())
                    return;
                if (auto* current = target.get())
                    static_cast<PatternMod*>(current->GetOwner())->showDraft(*cache, t, f);
            } catch (...) {
            }
        };
    }
    if (cache->handle && (!scene.projected || scene.target)) {
        scene.arm = [target, t, cache,
                     valid](std::function<void(tectonkit::editor::Handle)> update) {
            auto show = [target, t, cache, valid](const tectonkit::editor::Handle* state) {
                auto* current = state ? target.get() : Target{target.owner, target.block}.get();
                if (!current || (state && !valid()))
                    return false;
                auto* mod = static_cast<PatternMod*>(current->GetOwner());
                if (state && !mod->TestAFlag(A_MOD_BEING_EDITED))
                    return false;
                mod->drawTool(*cache, t, state);
                return true;
            };
            return tectonkit::editor::arm(cache->handle, t, cache->scale, cache->z, cache->axis,
                                          show, std::move(update));
        };
    }
    scene.options = cache->options;
    scene.rings = cache->rings;
    auto* node = GetCOREInterface()->GetINodeByHandle(cache->handle);
    auto* data = layer_block(pb, t);
    scene.available = data && snapshot_layers(*data, t, node, cache->axis, cache->z, cache->scale,
                                              read_rows(*data, t), scene.options.stack);
    scene.resolve = [target, t, cache](const std::vector<Row>& rows, tectonkit::LayerStack& stack) {
        auto* current = target.get();
        return current &&
               snapshot_layers(*current, t, GetCOREInterface()->GetINodeByHandle(cache->handle),
                               cache->axis, cache->z, cache->scale, rows, stack, true);
    };
    return scene;
}
void edit_layers(Target target, TimeValue t, IParamBlock2& pb) {
    if (auto* source = pb.GetINode(layerSource, t)) {
        auto handle = source->GetHandle();
        QDialog sharingDialog;
        sharingDialog.setWindowTitle("TECTON KIT — Shared influences");
        auto* layout = new QVBoxLayout(&sharingDialog);
        auto* label =
            new QLabel(QString("Layers follow %1. Edit the source pattern to change them.")
                           .arg(QString::fromWCharArray(source->GetName())));
        label->setTextFormat(Qt::PlainText);
        layout->addWidget(label);
        if (!layer_block(pb, t))
            label->setText("Source unavailable. Restore local layers or repair the source stack.");
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
        buttons->addButton("Restore local layers", QDialogButtonBox::AcceptRole);
        layout->addWidget(buttons);
        QObject::connect(buttons, &QDialogButtonBox::accepted, &sharingDialog, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &sharingDialog, &QDialog::reject);
        if (tectonkit::editor::run(sharingDialog) == QDialog::Accepted && target.get() &&
            !theHold.Holding() && GetCOREInterface()->GetTime() == t &&
            pb.GetINode(layerSource, t) && pb.GetINode(layerSource, t)->GetHandle() == handle)
            edit_control(t, L"Restore local influence layers",
                         [&] { return pb.SetValue(layerSource, t, static_cast<INode*>(nullptr)); });
        return;
    }
    auto* current = &pb;
    while (current) {
        auto rows = layer_draft(*current, t);
        std::vector<tectonkit::editor::Node> nodes;
        for (auto& row : rows)
            if (row.handle)
                if (auto* n = GetCOREInterface()->GetINodeByHandle(row.handle))
                    nodes.push_back({row.handle, n->GetName()});
        auto version = std::make_shared<unsigned long long>(
            static_cast<PatternMod*>(current->GetOwner())->revision.load());
        auto scene = preview_scene(target, *current, t, version);
        scene.pick = pick_for(target);
        bool reload = false;
        scene.reloadLayers = [&] { reload = true; };
        scene.commit = [target, t, version,
                        baseline = rows](const std::vector<Row>& draft) mutable -> std::wstring {
            try {
                auto* dest = target.get();
                if (!dest)
                    return L"The modifier was removed. Cancel this draft.";
                if (dest->GetINode(layerSource, t) || GetCOREInterface()->GetTime() != t ||
                    baseline != layer_draft(*dest, t))
                    return L"Frame or layers changed. Reload layers before editing further.";
                auto result = commit_layers(target, t, draft);
                if (result.empty()) {
                    dest = target.get();
                    if (dest) {
                        baseline = layer_draft(*dest, t);
                        *version = static_cast<PatternMod*>(dest->GetOwner())->revision.load();
                    }
                }
                return result;
            } catch (...) {
                return L"Could not verify the current layers. Reload and retry.";
            }
        };
        tectonkit::editor::edit(rows, nodes, scene);
        if (scene.viewport)
            scene.viewport(nullptr);
        if (!reload)
            break;
        current = target.get();
        t = GetCOREInterface()->GetTime();
    }
}

INT_PTR edit_once(Target target, int button, TimeValue t) {
    auto* pb = target.get();
    if (!pb)
        return FALSE;
    auto hwnd = GetCOREInterface()->GetMAXHWnd();
    {
        if (button == EDIT_LAYOUT) {
            auto scene = preview_scene(target, *pb, t);
            auto draft = scene.options;
            draft.width_mm = pb->GetFloat(width, t);
            draft.depth_mm = pb->GetFloat(depth, t);
            draft.thickness_mm = pb->GetFloat(thickness, t);
            draft.gap_mm = pb->GetFloat(gap, t);
            draft.minimum_cut_mm = pb->GetFloat(min_cut, t);
            draft.distribution = {current_pattern(*pb), pb->GetInt(seed_id, t),
                                  pb->GetInt(density_id, t), pb->GetInt(variation_id, t)};
            draft.repeat = read_repeat(*pb, t);
            draft.clip_after = pb->GetInt(clipAfter, t) != 0;
            if (draft.distribution.pattern == tectonkit::PatternId::motif) {
                tectonkit::designer::Design design;
                if (tectonkit::designer::decode(pb->GetStr(motifData, t), design))
                    draft.motif = std::move(design.motif);
            }
            auto u = pb->GetFloat(origin_u, t), v = pb->GetFloat(origin_v, t),
                 a = pb->GetFloat(rotation_id, t);
            draft.origin_u_mm = u;
            draft.origin_v_mm = v;
            draft.angle_degrees = a;
            LayoutGroup group;
            if (auto input = static_cast<PatternMod*>(pb->GetOwner())->input.load())
                group.sourceHandle = input->handle;
            group.members.push_back({target, u, v, a});
            scene.previewSelection = [&](const tectonkit::PanelPattern& g,
                                         tectonkit::editor::LayoutOptions opts) {
                return group.preview(g, opts);
            };
            scene.clearSelectionPreview = [&] { group.display.clear(); };
            scene.captureSelection = [&](int mode) { return group.capture(mode); };
            scene.validateLayout = [&](const tectonkit::PanelPattern& g,
                                       tectonkit::editor::LayoutOptions options) {
                group.settings = options;
                return group.validate(g);
            };
            if (tectonkit::editor::edit_layout(draft, scene))
                group.apply(draft);
            return TRUE;
        }
        if (button == EDIT_OPENINGS) {
            auto draft = read_cuts(*pb, t);
            auto scene = preview_scene(target, *pb, t);
            scene.pick = pick_for(target);
            scene.profile = [target, t](unsigned handle, tectonkit::planar::Ring& ring) {
                auto* n = GetCOREInterface()->GetINodeByHandle(handle);
                auto* block = target.get();
                return block && n && can_reference(n, block) &&
                       read_profile(n, t, GetSystemUnitScale(UNITS_MILLIMETERS), ring);
            };
            if (tectonkit::editor::edit_cuts(draft, scene) && target.get() && !theHold.Holding()) {
                edit_control(t, L"Edit openings and cutouts", [&] {
                    auto& o = draft.settings;
                    if (!pb->SetValue(borderMM, t, float(o.border)) ||
                        !pb->SetValue(revealMM, t, float(o.clearance)))
                        return false;
                    for (int i = 0; i < tectonkit::Openings::capacity; ++i) {
                        auto* cut = i < int(o.cuts.size()) ? &o.cuts[i] : nullptr;
                        INode* n = nullptr;
                        if (cut && cut->kind == tectonkit::CutKind::spline) {
                            n = GetCOREInterface()->GetINodeByHandle(draft.nodes[i].handle);
                            if (!n || !can_reference(n, pb))
                                return false;
                        }
                        if (pb->GetINode(openingNode, t, i) != n &&
                            !pb->SetValue(openingNode, t, n, i))
                            return false;
                        if (!pb->SetValue(openingType, t, cut ? int(cut->kind) : 0, i))
                            return false;
                        if (cut && (!pb->SetValue(openingU, t, float(cut->u), i) ||
                                    !pb->SetValue(openingV, t, float(cut->v), i) ||
                                    !pb->SetValue(openingWidth, t, float(cut->width), i) ||
                                    !pb->SetValue(openingHeight, t, float(cut->height), i)))
                            return false;
                    }
                    return true;
                });
            }
            return TRUE;
        }
        if (button == PATH_EDIT) {
            auto path = read_path(*pb, t);
            auto scene = preview_scene(target, *pb, t);
            if (!path.enabled) {
                if (scene.rings.size() != 1)
                    scene.rings.clear();
                path.closed = !scene.rings.empty();
            } else
                path.closed = scene.options.path.closed;
            if (tectonkit::editor::edit_path(path, scene) && target.get() && !theHold.Holding()) {
                edit_control(t, L"Edit path and corners", [&] {
                    return pb->SetValue(projectOn, t, FALSE) &&
                           pb->SetValue(pathHeight, t, float(path.height)) &&
                           pb->SetValue(pathDirection, t, int(path.reverse)) &&
                           pb->SetValue(pathAlign, t, int(path.alignment)) &&
                           pb->SetValue(pathShift, t, float(path.offset)) &&
                           pb->SetValue(pathSeam, t, float(path.seam)) &&
                           pb->SetValue(pathCorner, t, int(path.join)) &&
                           pb->SetValue(pathSize, t, float(path.radius)) &&
                           pb->SetValue(pathUnwrap, t, int(path.unwrapped)) &&
                           pb->SetValue(pathBend, t, int(path.bend)) &&
                           pb->SetValue(pathSplit, t, int(path.split_corners)) &&
                           pb->SetValue(pathSplitAngle, t, float(path.split_angle)) &&
                           pb->SetValue(pathJoint, t, float(path.corner_gap)) &&
                           pb->SetValue(followSpline, t, TRUE);
                });
            }
            return TRUE;
        }
        if (button == EDIT_EDGES) {
            auto e = read_edges(*pb, t);
            if (tectonkit::editor::edit_edges(e, preview_scene(target, *pb, t)) && target.get() &&
                !theHold.Holding()) {
                edit_control(t, L"Edit edges and normals", [&] {
                    return pb->SetValue(edgeProfile, t, int(e.profile)) &&
                           pb->SetValue(edgeWidthMM, t, float(e.width)) &&
                           pb->SetValue(edgeDepthMM, t, float(e.depth)) &&
                           pb->SetValue(edgeSegments, t, int(e.segments)) &&
                           pb->SetValue(edgeBottom, t, int(e.bottom)) &&
                           pb->SetValue(smoothEdges, t, int(e.smooth)) &&
                           pb->SetValue(explicitNormals, t, int(e.explicit_normals)) &&
                           pb->SetValue(creaseAngle, t, float(e.angle)) &&
                           pb->SetValue(normalBias, t, float(e.bias));
                });
            }
            return TRUE;
        }
        if (button == EDIT_SURFACE) {
            auto s = read_surface(*pb, t);
            if (tectonkit::editor::edit_surface(s) && target.get() && !theHold.Holding()) {
                edit_control(t, L"Edit surface mapping", [&] {
                    for (int i = 0; i < s.channels; ++i) {
                        auto& row = s.maps[i];
                        if (!pb->SetValue(uvMode, t, int(row.mode), i) ||
                            !pb->SetValue(uvWidth, t, float(row.size.x), i) ||
                            !pb->SetValue(uvHeight, t, float(row.size.y), i) ||
                            !pb->SetValue(uvAngle, t, float(row.size.z), i) ||
                            !pb->SetValue(uvOffset, t, max_vector(row.offset), i) ||
                            !pb->SetValue(uvJitter, t, max_vector(row.jitter), i))
                            return false;
                    }
                    for (int i = 0; i < s.slot_count; ++i)
                        if (!pb->SetValue(materialIDs, t, s.palette[i].id, i) ||
                            !pb->SetValue(materialWeights, t, s.palette[i].weight, i))
                            return false;
                    return pb->SetValue(surfaceSeed, t, s.seed) &&
                           pb->SetValue(weightedIDs, t, int(s.weighted)) &&
                           pb->SetValue(replaceIDs, t, int(s.replace_ids)) &&
                           pb->SetValue(replaceUV, t, int(s.replace_uv));
                });
            }
            return TRUE;
        }
        if (button == EDIT_MOTIF) {
            edit_motif(target, hwnd, t, *pb);
            return TRUE;
        }
        if (button == EDIT_REPEAT) {
            auto repeat = read_repeat(*pb, t);
            bool clip = pb->GetInt(clipAfter, t) != 0;
            auto ticks = [&](ParamID id) {
                return std::llround(pb->GetFloat(id, t) * tectonkit::planar::ticks_per_mm);
            };
            tectonkit::Lattice grid{
                current_pattern(*pb), pb->GetInt(seed_id, t), ticks(width),   ticks(depth),
                ticks(gap),           ticks(origin_u),        ticks(origin_v)};
            tectonkit::designer::Design draft;
            bool custom = grid.pattern == tectonkit::PatternId::motif;
            if (custom && !tectonkit::designer::decode(pb->GetStr(motifData, t), draft))
                return TRUE;
            if (tectonkit::gallery::edit_repeat(repeat, clip, grid, pb->GetFloat(rotation_id, t),
                                                custom ? &draft.motif : nullptr,
                                                preview_scene(target, *pb, t)) &&
                target.get() && !theHold.Holding()) {
                edit_control(t, L"Edit pattern repeat",
                             [&] { return write_repeat(pb, t, repeat, clip); });
            }
            return TRUE;
        }
        if (button == EDIT_LAYERS) {
            edit_layers(target, t, *pb);
            return TRUE;
        }
    }
    if (button == CHOOSE_PATTERN) {
        const auto chosen =
            tectonkit::gallery::choose(current_pattern(*pb), pb->GetInt(seed_id),
                                       {pb->GetFloat(width, t), pb->GetFloat(depth, t),
                                        pb->GetFloat(gap, t), pb->GetFloat(rotation_id, t)},
                                       preview_scene(target, *pb, t));
        if (chosen != tectonkit::PatternId::legacy && target.get() && !theHold.Holding() &&
            pb->GetInt(pattern_id) != static_cast<int>(chosen)) {
            edit_control(t, L"Select panel pattern",
                         [&] { return pb->SetValue(pattern_id, t, static_cast<int>(chosen)); });
        }
        return TRUE;
    }
    return FALSE;
}
INT_PTR open_editor(Target base, int button) {
    namespace ui = tectonkit::editor;
    // Layers support repeated Apply and maintain their own baseline.
    if (button == EDIT_LAYERS)
        return edit_once(base, button, GetCOREInterface()->GetTime());
    while (auto* pb = base.get()) {
        Target target = base;
        target.frame = GetCOREInterface()->GetTime();
        target.stamp = static_cast<PatternMod*>(pb->GetOwner())->revision.load();
        ui::Session binding{[target] { return target.get() != nullptr; }};
        struct Reset {
            Target base;
            ~Reset() {
                try {
                    tectonkit::editor::session = nullptr;
                    if (auto* current = base.get())
                        static_cast<PatternMod*>(current->GetOwner())->clearDraft();
                } catch (...) {
                }
            }
        } reset{base};
        ui::session = &binding;
        auto result = edit_once(target, button, target.frame);
        if (!binding.reload)
            return result;
    }
    return FALSE;
}
// Paint the four placement illustrations at the actual control resolution. The native
// buttons retain their window text, focus, tab navigation and BN_CLICKED handling.
bool paint_placement(const DRAWITEMSTRUCT& draw) {
    using tectonkit::visual::Diagram;
    Diagram diagram;
    switch (draw.CtlID) {
    case PLACE_FILL:
        diagram = Diagram::outline;
        break;
    case PATH_ON:
        diagram = Diagram::path;
        break;
    case CONF_ON:
        diagram = Diagram::project;
        break;
    case PLACE_MESH:
        diagram = Diagram::mesh;
        break;
    default:
        return false;
    }
    const bool mesh = draw.CtlID == PLACE_MESH;
    const bool active =
        mesh || GetPropW(draw.hwndItem, L"TectonActive") || (draw.itemState & ODS_SELECTED);
    const auto dc = draw.hDC;
    RECT box = draw.rcItem;
    const int w = box.right - box.left, h = box.bottom - box.top;
    bool side = draw.CtlID == CONF_ON;
    const int iw = side ? w / 3 : w, ih = mesh || side ? h : h * 2 / 3;
    auto image = tectonkit::visual::diagram(diagram, {iw, ih}, active);
    if (image.isNull())
        return false;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = iw;
    info.bmiHeader.biHeight = -ih;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    const auto saved = SaveDC(dc);
    if (!saved)
        return false;
    auto brush = static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc, active ? RGB(25, 72, 67) : RGB(32, 41, 48));
    FillRect(dc, &box, brush);
    StretchDIBits(dc, box.left, box.top, iw, ih, 0, 0, iw, ih, image.constBits(), &info,
                  DIB_RGB_COLORS, SRCCOPY);
    if (!mesh) {
        auto caption = box;
        if (side)
            caption.left += iw;
        else
            caption.top += ih;
        wchar_t text[64]{};
        GetWindowTextW(draw.hwndItem, text, 64);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(239, 249, 245));
        SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(draw.hwndItem, WM_GETFONT, 0, 0)));
        DrawTextW(dc, text, -1, &caption, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
    SetDCBrushColor(dc, active ? RGB(107, 222, 192) : RGB(76, 95, 101));
    FrameRect(dc, &box, brush);
    if (active) {
        box.top = box.bottom - std::max(2, h / 20);
        FillRect(dc, &box, brush);
    }
    if (draw.itemState & ODS_FOCUS) {
        box = draw.rcItem;
        InflateRect(&box, -3, -3);
        DrawFocusRect(dc, &box);
    }
    RestoreDC(dc, saved);
    return true;
}
INT_PTR PatternDialog::DlgProc(TimeValue t, IParamMap2* map, HWND hwnd, UINT msg, WPARAM wp,
                               LPARAM lp) try {
    if (msg == WM_DRAWITEM && lp && wp && paint_placement(*reinterpret_cast<DRAWITEMSTRUCT*>(lp)))
        return TRUE;
    constexpr UINT_PTR timer = 0x544b;
    const bool refresh = GetDlgItem(hwnd, STATUS_TEXT) || GetDlgItem(hwnd, CONF_STATUS) ||
                         GetDlgItem(hwnd, PERF_STATUS) || GetDlgItem(hwnd, CURRENT_PATTERN) ||
                         GetDlgItem(hwnd, GAP_EDIT) || GetDlgItem(hwnd, DIAG_TEXT);
    if (msg == WM_INITDIALOG && refresh) {
        SetTimer(hwnd, timer, 250, nullptr);
        msg = WM_TIMER;
        wp = timer;
    }
    if (msg == WM_DESTROY && refresh) {
        KillTimer(hwnd, timer);
        if (GetDlgItem(hwnd, STATUS_TEXT))
            for (int ctrl : {PLACE_FILL, PATH_ON, CONF_ON})
                RemovePropW(GetDlgItem(hwnd, ctrl), L"TectonActive");
    }
    if (msg != WM_COMMAND && !(msg == WM_TIMER && wp == timer))
        return FALSE;
    auto* pb = map ? map->GetParamBlock() : nullptr;
    if (!pb)
        return FALSE;
    if (msg == WM_COMMAND && HIWORD(wp) == BN_CLICKED) {
        int button = LOWORD(wp);
        if (button == PLACE_FILL || button == PATH_ON || button == CONF_ON) {
            auto* owner = pb->GetOwner();
            if (!owner || owner->ClassID() != patternClassId ||
                static_cast<PatternMod*>(owner)->directInput.load())
                return FALSE;
            const int path = button == PATH_ON;
            const int project = button == CONF_ON;
            if (pb->GetInt(followSpline, t) != path || pb->GetInt(projectOn, t) != project)
                edit_control(t, L"Change pattern placement", [&] {
                    // Clear the incompatible mode first, including during intermediate evaluation.
                    if (path)
                        return pb->SetValue(projectOn, t, FALSE) &&
                               pb->SetValue(followSpline, t, TRUE);
                    return pb->SetValue(followSpline, t, FALSE) &&
                           pb->SetValue(projectOn, t, project);
                });
            return TRUE;
        }
        if (button == PERF_CLEAR) {
            auto* owner = pb->GetOwner();
            if (!owner || owner->ClassID() != patternClassId)
                return FALSE;
            static_cast<PatternMod*>(owner)->releaseCaches();
            return TRUE;
        }
        if (button == PERF_BAKE) {
            auto* owner = pb->GetOwner();
            if (!owner || owner->ClassID() != patternClassId)
                return FALSE;
            auto scene = static_cast<PatternMod*>(owner)->input.load();
            if (!scene || !scene->handle)
                return FALSE;
            auto handle = scene->handle;
            QTimer::singleShot(0, [handle] {
                auto* ip = GetCOREInterface();
                auto* node = ip->GetINodeByHandle(handle);
                if (!node)
                    return;
                auto count = motifTools.bakeInstances(node);
                if (!count)
                    ip->DisplayTempPrompt(L"Could not bake. Use Tecton Pattern at the top of the "
                                          L"stack and at most 4096 panels.");
            });
            return TRUE;
        }
        if (button == CONF_CLEAR) {
            edit_control(t, L"Clear projection target", [&] {
                return pb->SetValue(projectNode, t, static_cast<INode*>(nullptr));
            });
            return TRUE;
        }
        if (button != EDIT_LAYOUT && button != EDIT_OPENINGS && button != EDIT_MOTIF &&
            button != EDIT_LAYERS && button != EDIT_REPEAT && button != PATH_EDIT &&
            button != EDIT_SURFACE && button != EDIT_EDGES && button != CHOOSE_PATTERN)
            return FALSE;
        Target target{Animatable::GetHandleByAnim(pb->GetOwner()), Animatable::GetHandleByAnim(pb)};
        // Return to Max before starting an editor so its rollout undo scope has ended.
        QTimer::singleShot(0, [target, button] {
            try {
                if (auto* active = tectonkit::editor::current.data()) {
                    active->raise();
                    active->activateWindow();
                    return;
                }
                open_editor(target, button);
            } catch (...) {
            }
            auto* ip = GetCOREInterface();
            if (ip->GetCurPickMode() == &picker)
                ip->ClearPickMode();
        });
        return TRUE;
    }
    if (msg == WM_TIMER && wp == timer && map && map->GetParamBlock()) {
        auto* owner = map->GetParamBlock()->GetOwner();
        if (!owner || owner->ClassID() != patternClassId)
            return FALSE;
        const int value = static_cast<PatternMod*>(owner)->status.load();
        wchar_t line[160]{}, old[160]{};
        auto label = [&](int control, const wchar_t* text) {
            GetDlgItemTextW(hwnd, control, old, 160);
            if (std::wcscmp(old, text) != 0)
                SetDlgItemTextW(hwnd, control, text);
        };
        const bool direct = static_cast<PatternMod*>(owner)->directInput.load();
        const bool path = !direct && pb->GetInt(followSpline, t);
        const bool project = !direct && pb->GetInt(projectOn, t);
        if (GetDlgItem(hwnd, DIAG_TEXT)) {
            if (value < 0)
                label(DIAG_TEXT, L"Waiting for valid geometry.");
            else if (!pb->GetInt(checkPanels, t) && !pb->GetInt(resolvePanels, t))
                label(DIAG_TEXT, L"Overlap checks are off.");
            else if (pb->GetInt(checkPending, t))
                label(DIAG_TEXT, L"Checking geometry...");
            else {
                swprintf_s(line, L"Overlapping pairs: %d\nSelf-intersections: %d",
                           pb->GetInt(overlapPairs, t), pb->GetInt(selfCount, t));
                label(DIAG_TEXT, line);
            }
            return FALSE;
        }
        if (GetDlgItem(hwnd, PERF_STATUS)) {
            label(PROXY_LABEL,
                  pb->GetInt(viewportQuality, t) == 2 ? L"Box Limit" : L"Sample Limit");
            auto* mod = static_cast<PatternMod*>(owner);
            EnableWindow(GetDlgItem(hwnd, LOD_EDIT),
                         map->GetParamBlock()->GetInt(viewportQuality, t) == 4);
            EnableWindow(GetDlgItem(hwnd, LOD_SPIN),
                         map->GetParamBlock()->GetInt(viewportQuality, t) == 4);
            for (int control : {DETAIL_EDIT, DETAIL_SPIN})
                EnableWindow(GetDlgItem(hwnd, control),
                             map->GetParamBlock()->GetInt(viewportQuality, t) == 4);
            EnableWindow(GetDlgItem(hwnd, BG_CHECK),
                         map->GetParamBlock()->GetInt(viewportQuality, t) == 3);
            EnableWindow(GetDlgItem(hwnd, WORK_EDIT), !mod->allowAll.load());
            EnableWindow(GetDlgItem(hwnd, WORK_SPIN), !mod->allowAll.load());
            const wchar_t* mode = mod->detailMode == 4 ? L"Nitrous"
                                  : mod->detailMode == 3
                                      ? (mod->stage == 1 ? L"Refining" : L"Sample")
                                  : mod->detailMode == 2 ? L"Boxes"
                                  : mod->detailMode == 1 ? L"Draft"
                                                         : L"Full";
            if (value < 0)
                swprintf_s(line, L"%ls", message(value));
            else if (auto current = mod->display.load();
                     current && mod->detailMode == 4 && current->lod == 3)
                swprintf_s(line, L"Detail / %d instances\n%d meshes, %d KB\n%d uploads",
                           current->instances.load(), current->detailGroups.load(),
                           current->detailKB.load(), current->detailUploads.load());
            else if (auto gpu = mod->display.load(); gpu && mod->detailMode == 4)
                swprintf_s(line,
                           L"Nitrous / %d instances\n%d chunks, %d culled\n%d reused, %d uploads",
                           gpu->instances.load(), gpu->chunks.load(), gpu->culled.load(),
                           gpu->reused.load(), gpu->uploads.load());
            else
                swprintf_s(line, L"%ls   /   %d workers\n%d built, %d reused\nPanel cache %d KB",
                           mode, mod->workers.load(), mod->built.load(), mod->reused.load(),
                           mod->memoryKB.load());
            swprintf_s(old, L"Build %.2f ms\nConvert %.2f ms", mod->generationUS.load() / 1000.,
                       mod->conversionUS.load() / 1000.);
            SetDlgItemTextW(hwnd, PROFILE_TIMES, old);
            GetDlgItemTextW(hwnd, PERF_STATUS, old, 160);
            if (std::wcscmp(line, old) != 0)
                SetDlgItemTextW(hwnd, PERF_STATUS, line);
            return FALSE;
        }
        if (GetDlgItem(hwnd, CONF_STATUS)) {
            auto report = static_cast<PatternMod*>(owner)->projection.load();
            const bool enabled = direct || project;
            for (int ctrl : {CONF_RIGID, CONF_DEFORM, CONF_ALIGN, CONF_DIST, CONF_DSPIN,
                             CONF_OFFSET, CONF_OSPIN, CONF_GUIDES})
                EnableWindow(GetDlgItem(hwnd, ctrl), enabled);
            EnableWindow(GetDlgItem(hwnd, CONF_EXACT), project);
            EnableWindow(GetDlgItem(hwnd, CONF_JOINT), direct);
            bool deform = enabled && pb->GetInt(projectMode, t) == 1;
            for (int ctrl : {CONF_STEPS, CONF_SSPIN, CONF_ADAPT})
                EnableWindow(GetDlgItem(hwnd, ctrl), deform);
            for (int ctrl : {CONF_TOL, CONF_TSPIN})
                EnableWindow(GetDlgItem(hwnd, ctrl), deform && pb->GetInt(projectAdaptive, t));
            EnableWindow(GetDlgItem(hwnd, CONF_SMOOTH), enabled && pb->GetInt(projectAlign, t));
            if (!enabled)
                swprintf_s(line, L"Apply to a mesh or choose Project onto Mesh under Placement.");
            else if (report && report->overlap_a)
                swprintf_s(line, L"Unfolded faces %zu and %zu overlap. Split the selection.",
                           report->overlap_a, report->overlap_b);
            else if (report && report->corner_samples && value >= 0)
                swprintf_s(
                    line,
                    L"%zu placed, %zu missed\n%zu fold vertices\n%zu fallbacks\nMax error %.5g mm",
                    report->placed, report->missed, report->corner_samples,
                    report->corner_fallbacks, report->max_corner_error_mm);
            else if (report && report->faces && (value >= 0 || value == miss_error))
                swprintf_s(line,
                           L"%zu faces, %zu edge-on ignored\n%zu placed, %zu missed\n%zu beyond "
                           L"reach\n%zu with multiple hits\n%zu refined, %ls",
                           report->faces, report->ignored, report->placed, report->missed,
                           report->distant, report->multiple, report->refined,
                           report->reused ? L"cache hit" : L"rebuilt");
            else
                swprintf_s(line, L"%ls", message(value));
            GetDlgItemTextW(hwnd, CONF_STATUS, old, 160);
            if (std::wcscmp(line, old) != 0)
                SetDlgItemTextW(hwnd, CONF_STATUS, line);
            return FALSE;
        }
        if (GetDlgItem(hwnd, STATUS_TEXT)) {
            label(PLACE_MODE, direct    ? L"Cover Mesh Faces"
                              : path    ? L"Follow Path"
                              : project ? L"Project onto Mesh"
                                        : L"Fill Outline");
            auto show = [&](int control, bool visible) {
                HWND child = GetDlgItem(hwnd, control);
                if (child && bool(GetWindowLongPtr(child, GWL_STYLE) & WS_VISIBLE) != visible)
                    ShowWindow(child, visible ? SW_SHOWNA : SW_HIDE);
            };
            for (int ctrl : {PLACE_FILL, PATH_ON, CONF_ON})
                show(ctrl, !direct);
            show(PLACE_MESH, direct);
            const auto selected = path ? PATH_ON : project ? CONF_ON : PLACE_FILL;
            for (int ctrl : {PLACE_FILL, PATH_ON, CONF_ON}) {
                auto button = GetDlgItem(hwnd, ctrl);
                const bool active = ctrl == selected;
                if (active != (GetPropW(button, L"TectonActive") != nullptr)) {
                    if (active)
                        SetPropW(button, L"TectonActive", button);
                    else
                        RemovePropW(button, L"TectonActive");
                    InvalidateRect(button, nullptr, FALSE);
                }
            }
            for (int ctrl : {PATH_EDIT, RES_LABEL, RES_EDIT, RES_SPIN})
                show(ctrl, path);
            for (int ctrl : {CONF_TARGET, CONF_CLEAR})
                show(ctrl, project && !path);
            show(CONF_SELECT, direct || (project && !path));
            show(PLACE_HINT, !project && !path);
            label(PLACE_HINT, direct ? L"Mesh Fitting controls how panels follow faces."
                                     : L"Use closed outlines. Inner loops create holes.");
            const int issue = static_cast<PatternMod*>(owner)->layerIssue.load();
            if (path && project)
                swprintf_s(line, L"Choose one placement mode.");
            else if (value == board_error && path)
                swprintf_s(line, L"Herringbone needs Width at least as large as Height.");
            else if (value == layer_error && issue)
                swprintf_s(line, L"Layer %d: check settings, replace source or mute.", issue);
            else if (value <= 0)
                swprintf_s(line, L"%ls", message(value));
            else
                swprintf_s(line, L"%ls (%d)", message(value), value);
            label(STATUS_TEXT, line);
            return FALSE;
        }
        const auto id = current_pattern(*pb);
        const bool standard = id != tectonkit::PatternId::motif;
        if (GetDlgItem(hwnd, GAP_EDIT)) {
            for (int ctrl : {GAP_EDIT, GAP_SPIN})
                EnableWindow(GetDlgItem(hwnd, ctrl), standard);
            return FALSE;
        }
        label(CURRENT_PATTERN, tectonkit::gallery::label(id));
        label(DEPTH_LABEL, path ? L"Height (mm)" : L"Depth (mm)");
        for (int ctrl : {THICK_EDIT, THICK_SPIN})
            EnableWindow(GetDlgItem(hwnd, ctrl), standard);
        const bool usesWidth = standard && !tectonkit::strips(id);
        const bool usesDepth = standard && id != tectonkit::PatternId::hexagon;
        for (int ctrl : {WIDTH_EDIT, WIDTH_SPIN})
            EnableWindow(GetDlgItem(hwnd, ctrl), usesWidth);
        for (int ctrl : {DEPTH_EDIT, DEPTH_SPIN})
            EnableWindow(GetDlgItem(hwnd, ctrl), usesDepth);
    }
    return FALSE;
} catch (...) {
    return FALSE;
}

void* Descriptor::Create(BOOL) {
    try {
        return new PatternMod();
    } catch (...) {
        return nullptr;
    }
}
} // namespace
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH)
        module = instance;
    return TRUE;
}
namespace {
bool listening = false;
// Batch owns short-lived events. Never open a log or invoke MAXScript on teardown.
void signal_phase(const wchar_t* phase) noexcept {
    wchar_t token[33]{}, name[96]{};
    if (GetEnvironmentVariableW(L"TK_BATCH_TRACE", token, 33) != 32 ||
        std::wcsspn(token, L"0123456789abcdef") != 32)
        return;
    if (swprintf_s(name, L"Local\\TectonBatch_%ls_%ls", token, phase) < 0)
        return;
    if (auto event = OpenEventW(EVENT_MODIFY_STATE, FALSE, name)) {
        SetEvent(event);
        CloseHandle(event);
    }
}
// These observers run only in instrumented Batch processes. MAXScript
// objects must not be touched after NOTIFY_MXS_SHUTDOWN.
void observe_exit(void*, NotifyInfo* info) noexcept {
    if (info->intcode == NOTIFY_MXS_SHUTDOWN)
        signal_phase(L"scriptStopped");
    if (info->intcode == NOTIFY_PLUGINS_PRE_SHUTDOWN)
        signal_phase(L"beforePlugins");
}
bool tracing = false;
void drain_workers() {
    tectonkit::shutdown_refinements();
    tectonkit::shutdown_workers();
}
// Drain while Max is still live. Module unload also covers deferred plug-ins
// and hosts that skip the shutdown notification.
void on_shutdown(void*, NotifyInfo*) noexcept try {
    closing = true;
    signal_phase(L"shutdown");
    drain_workers();
    signal_phase(L"drained");
} catch (...) {
    // LibShutdown retries without throwing across the SDK boundary.
}
} // namespace
extern "C" {
__declspec(dllexport) int LibInitialize() noexcept try {
    closing = false;
    if (!listening)
        listening = RegisterNotification(on_shutdown, nullptr, NOTIFY_SYSTEM_SHUTDOWN) != 0;
    if (listening && !tracing && GetEnvironmentVariableW(L"TK_BATCH_TRACE", nullptr, 0)) {
        tracing = true;
        const auto script = RegisterNotification(observe_exit, nullptr, NOTIFY_MXS_SHUTDOWN);
        const auto plugins =
            RegisterNotification(observe_exit, nullptr, NOTIFY_PLUGINS_PRE_SHUTDOWN);
        if (script && plugins)
            signal_phase(L"observers");
    }
    if (listening)
        signal_phase(L"initialized");
    return listening ? TRUE : FALSE;
} catch (...) {
    return FALSE;
}
__declspec(dllexport) int LibShutdown() noexcept try {
    closing = true;
    signal_phase(L"unloading");
    if (tracing) {
        UnRegisterNotification(observe_exit, nullptr);
        tracing = false;
    }
    if (listening) {
        UnRegisterNotification(on_shutdown, nullptr, NOTIFY_SYSTEM_SHUTDOWN);
        listening = false;
    }
    drain_workers();
    signal_phase(L"cleanup");
    return TRUE;
} catch (...) {
    return FALSE;
}
__declspec(dllexport) const MCHAR* LibDescription() { return L"TECTON KIT Pattern"; }
__declspec(dllexport) int LibNumberClasses() { return 1; }
__declspec(dllexport) ClassDesc* LibClassDesc(int i) { return i == 0 ? &descriptor : nullptr; }
__declspec(dllexport) ULONG LibVersion() { return VERSION_3DSMAX; }
}
