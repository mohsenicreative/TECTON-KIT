-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

-- Run only through scripts/test-nitrous.ps1 in a new, empty Max process.
(
    local env=dotNetClass "System.Environment"
    local folder=env.GetEnvironmentVariable "TK_NITROUS_DIR"
    if folder==undefined or objects.count!=0 do throw "Expected an isolated test session"
    local output=createFile (folder+"\\result.txt")
    format "Starting %\n" (maxVersion()) to:output
    flush output
    try (
        fileIn ((getFilenamePath (getSourceFileName()))+"..\\..\\scripts\\load-max2027.ms")
        local mm=units.decodeValue "1mm"
        local makePattern=globalVars.get #TectonPattern
        local checkBoard=rectangle width:(1000*mm) length:(800*mm)
        local scanMod=makePattern widthMM:95 depthMM:95 gapMM:5 checkPanels:true backgroundChecks:true
        addModifier checkBoard scanMod
        local initialScan=snapshotAsMesh checkBoard
        if scanMod.checkPending!=1 do throw "Background inspection not started"
        local scanLimit=timeStamp()+10000
        while scanMod.checkPending==1 and timeStamp()<scanLimit do (
            sleep 0.02
            windows.processPostedMessages()
        )
        if scanMod.overlapPairs!=0 do throw "Background scan failed"
        scanMod.minimumVolumeCM3=0.01
        local repeatedScan=snapshotAsMesh checkBoard
        scanLimit=timeStamp()+10000
        while scanMod.checkPending==1 and timeStamp()<scanLimit do (
            sleep 0.02
            windows.processPostedMessages()
        )
        format "Inspection reused % pairs %\n" scanMod.checkedPanelsReused scanMod.overlapPairs to:output
        if scanMod.checkedPanelsReused!=80 or scanMod.overlapPairs!=0 do throw "Incremental check"
        scanMod.panelClearanceMM=6
        local supersededScan=snapshotAsMesh checkBoard
        scanMod.panelClearanceMM=7
        local finalScan=snapshotAsMesh checkBoard
        scanLimit=timeStamp()+10000
        while scanMod.checkPending==1 and timeStamp()<scanLimit do (
            sleep 0.02
            windows.processPostedMessages()
        )
        if scanMod.overlapPairs!=142 or scanMod.conflictEdgeCount==0 do throw "Superseded check"
        scanMod.resolvePanels=true
        if (snapshotAsMesh checkBoard).numfaces>=initialScan.numfaces or scanMod.checkPending!=0 do throw "Blocking cleanup"
        delete checkBoard
        -- Queue simultaneous edits, supersede every draft and delete one pending source.
        local burstNodes=#()
        local req0=0
        local draw0=0
        with redraw off (
            for slot=1 to 7 do (
                local piece=rectangle width:(3200*mm) length:(3000*mm)
                local fx=makePattern widthMM:95 depthMM:95 gapMM:5 edgeProfile:1 proxyLimit:96 viewportQuality:3
                addModifier piece fx
                append burstNodes piece
            )
            req0=burstNodes[1].modifiers[1].autoRefineRequests
            draw0=burstNodes[1].modifiers[1].autoRefineRedraws
            for edit=1 to 3 do for slot=1 to 7 do (
                local fx=burstNodes[slot].modifiers[1]
                fx.thicknessMM=edit*10+slot
                local draft=snapshotAsMesh burstNodes[slot]
                if fx.lastPreviewDetail!=3 or draft.numfaces<12 do throw "Missing burst draft"
            )
            delete burstNodes[7]
            if isValidNode burstNodes[7] do throw "Pending source still in scene"
        )
        local deadline=timeStamp()+10000
        local meter=burstNodes[1].modifiers[1]
        while timeStamp()<deadline and (meter.autoRefineRequests-req0<6 or meter.autoRefineRedraws==draw0) do (
            sleep 0.025
            windows.processPostedMessages()
        )
        sleep 0.05
        windows.processPostedMessages()
        local requests=meter.autoRefineRequests-req0
        local draws=meter.autoRefineRedraws-draw0
        format "Burst requests % redraws %\n" requests draws to:output
        flush output
        -- A deleted node can leave its modifier alive (for example through undo).
        -- Require at most one request per modifier and at least one shared redraw.
        if requests<6 or requests>7 or draws<1 or draws>=requests do throw "Unexpected refinement count"
        for slot=1 to 6 do (
            local piece=burstNodes[slot]
            local fx=piece.modifiers[1]
            local finalMesh=snapshotAsMesh piece
            if fx.lastPreviewDetail!=0 or abs(piece.max.z/mm-(30+slot))>0.02 do throw "Stale refinement"
            fx.viewportQuality=0
            fx.panelCacheMB=0
            local expectedMesh=snapshotAsMesh piece
            if finalMesh.numfaces!=expectedMesh.numfaces or finalMesh.numverts!=expectedMesh.numverts do throw "Burst topology"
            for v=1 to finalMesh.numverts do if (getVert finalMesh v)!=(getVert expectedMesh v) do throw "Burst position"
            for f=1 to finalMesh.numfaces do if (getFace finalMesh f)!=(getFace expectedMesh f) do throw "Burst index"
            delete piece
        )
        local board=rectangle width:(3200*mm) length:(3000*mm)
        local pat=makePattern widthMM:95 depthMM:95 gapMM:5 edgeProfile:1 proxyLimit:96 viewportQuality:4 lodPixels:320
        addModifier board pat
        local cam=targetCamera pos:([0,-2500,3500]*mm) target:(targetObject pos:[0,0,0])
        cam.fov=52
        clearSelection()
        viewport.setLayout #layout_1
        viewport.setCamera cam
        viewport.setRenderLevel #smoothhighlights
        board.wirecolor=color 200 70 40
        pat.lodPixels=500
        fn probe modifier cameraNode factor unitScale dest logFile label = (
            cameraNode.pos=([0,-2500,3500]*factor*unitScale)
            for j=1 to 6 do (
                completeRedraw()
                windows.processPostedMessages()
                sleep 0.08
            )
            local img=gw.getViewportDib()
            img.filename=dest+"\\"+label+".png"
            save img
            local thumb=bitmap 640 320 filename:(dest+"\\"+label+"-small.png")
            copy img thumb
            save thumb
            local blue=0
            if label=="far" do (
                for y=130 to 189 do (
                    for p in (getPixels thumb [290,y] 60) where p.b>p.r+20 and p.g>p.r+20 do blue+=1
                )
                format "Cyan pixels %\n" blue to:logFile

            )
            close thumb
            format "% %x% mode % lines % uploaded % uploads % draws % LOD %\n" label img.width img.height modifier.lastPreviewDetail modifier.previewSegments modifier.uploadedSegments modifier.previewUploads modifier.previewDraws modifier.previewLOD to:logFile
            format "span % " modifier.previewPixelSpan to:logFile
            format "chunks % reused % culled % instances %\n" modifier.previewChunks modifier.previewReusedChunks modifier.previewCulledChunks modifier.previewInstances to:logFile
            format "prototypes % detailKB % uploaded % detailBufferInstances % UV mask %\n" modifier.detailPrototypes modifier.detailCacheKB modifier.detailUploads modifier.detailBufferInstances modifier.detailUVMask to:logFile
            format "profile us generation % plan % convert % wire % detail % view % items % streams hit % write % KB % packed % materials %\n" modifier.generationUS modifier.previewPlanUS modifier.conversionUS modifier.previewWireUS modifier.previewDetailUS modifier.previewViewUS modifier.previewItems modifier.detailStreamHits modifier.detailStreamWrites modifier.detailStreamKB modifier.detailPackedPanels modifier.detailMaterials to:logFile
            close img
            flush logFile
            #(modifier.previewLOD,modifier.previewDraws,modifier.previewUploads,blue,modifier.previewInstances)
        )
        local nearA=probe pat cam 1 mm folder output "near"
        -- Visit the same projected size in both directions inside the hysteresis band.
        local band=pat.previewPixelSpan/550.0
        local upper=probe pat cam (band/3) mm folder output "upper"
        local receding=probe pat cam band mm folder output "receding"
        local farA=probe pat cam 20 mm folder output "far"
        local approaching=probe pat cam band mm folder output "approaching"
        local lower=probe pat cam (band/3) mm folder output "lower"
        if upper[1]!=1 or lower[1]!=3 do throw "Detail hysteresis"
        local nearB=probe pat cam 1 mm folder output "return"

        if nearA[1]!=1 or farA[1]!=2 or nearB[1]!=1 do throw "Camera LOD transition"
        if farA[2]<=nearA[2] or pat.uploadedSegments!=1152 do throw "Missing hardware draw"
        if farA[4]<10 do throw "Missing visible proxy"
        if nearB[3]!=nearA[3] or farA[5]!=96 do throw "Unexpected buffer rebuild"
        if (snapshotAsMesh board).numfaces!=19200 do throw "Stack lost full mesh"
        local material1=standardMaterial diffuse:(color 240 60 30) selfIllumAmount:80
        local tiles=checker color1:(color 235 30 15) color2:(color 10 230 50)
        material1.diffuseMap=tiles
        board.material=material1
        showTextureMap material1 tiles true
        pat.uvMode[1]=2
        pat.uvWidthMM[1]=95
        pat.uvHeightMM[1]=95
        pat.uvMode[4]=2
        local middle=probe pat cam (band*0.45) mm folder output "mapped"
        local before=pat.detailUploads
        local warm=probe pat cam (band*0.46) mm folder output "warm"
        if pat.detailUploads!=before or pat.detailBufferInstances!=960 or pat.detailUVMask!=9 or pat.detailCacheKB<=0 do throw "Detail buffer reuse"
        pat.detailCacheMB=0
        local fallback=probe pat cam (band*0.45) mm folder output "reference"
        if fallback[1]!=1 or pat.detailCacheKB!=0 do throw "Zero detail budget"
        fn checkTexture dir imageA imageB report = (
            local a=openBitmap (dir+"\\"+imageA+".png")
            local b=openBitmap (dir+"\\"+imageB+".png")
            local errorSum=0.0
            local red=0
            local green=0
            for y=-90 to 89 do (
                local rowA=getPixels a [a.width/2-120,a.height/2+y] 240
                local rowB=getPixels b [b.width/2-120,b.height/2+y] 240
                for k=1 to 240 do (
                    local x=rowA[k]
                    local ref=rowB[k]
                    if x.r>x.g+40 do red+=1
                    if x.g>x.r+40 do green+=1
                    errorSum+=(abs(x.r-ref.r))+(abs(x.g-ref.g))+(abs(x.b-ref.b))
                )
            )
            close a
            close b
            local meanError=errorSum/(3*240*180)
            format "Checker red % green % mean RGB error %\n" red green meanError to:report
            if red<100 or green<100 or meanError>12 do throw "Material and UV appearance"
        )
        checkTexture folder "mapped" "reference" output
        pat.detailCacheMB=32
        local multi=multiMaterial numsubs:2
        multi[1]=standardMaterial diffuse:(color 235 20 20) selfIllumAmount:90
        multi[2]=standardMaterial diffuse:(color 20 230 20) selfIllumAmount:90
        pat.materialIDs[1]=1
        pat.materialIDs[2]=2
        pat.materialWeights[1]=1
        pat.materialWeights[2]=1
        pat.weightedIDs=true
        board.material=multi
        local safe=probe pat cam (band*0.45) mm folder output "multi"
        -- Two equal-size material groups share the same sequential index stream.
        if pat.detailPrototypes!=2 or pat.detailStreamHits<1 or pat.detailStreamWrites>9 do throw "Shared indices"
        pat.uvJitter[1]=[1,1,0]
        local varied=probe pat cam (band*0.45) mm folder output "varied"
        pat.uvOffset[1]=[0.125,0.25,0]
        local revised=probe pat cam (band*0.45) mm folder output "updated"
        if safe[1]!=3 or varied[1]!=3 or pat.detailMaterials!=2 or pat.detailPackedPanels!=960 do throw "Material or UV batches"
        if pat.detailStreamHits!=4*pat.detailPrototypes or pat.detailStreamWrites!=pat.detailPrototypes do throw "Partial stream replacement"
        pat.detailCacheMB=0
        local multiRef=probe pat cam (band*0.45) mm folder output "multiRef"
        checkTexture folder "updated" "multiRef" output
        board.material=material1
        local jitterRef=probe pat cam (band*0.45) mm folder output "jitterRef"
        pat.detailCacheMB=32
        local jitter=probe pat cam (band*0.45) mm folder output "jitter"
        if jitter[1]!=3 or pat.detailPackedPanels!=960 do throw "Packed UV fallback"
        checkTexture folder "jitter" "jitterRef" output
        pat.weightedIDs=false
        pat.uvJitter[1]=[0,0,0]
        pat.uvOffset[1]=[0,0,0]
        board.material=undefined
        pat.uvMode[1]=0
        pat.uvMode[4]=0
        board.width=3175*mm
        local clipped=probe pat cam (band*0.45) mm folder output "clipped"
        if clipped[1]!=3 or pat.detailPrototypes<2 do throw "Distinct clipped prototype"
        board.width=3200*mm
        pat.proxyLimit=960
        pat.profileGPU=true
        local dense=probe pat cam 20 mm folder output "dense"
        if dense[5]!=960 or pat.previewChunks!=16 or pat.previewItems!=1 do throw "Dense instance count"
        local marker=point pos:([-1300,-1200,0]*mm) size:(5*mm)
        pat.layerType[1]=6
        pat.layerNode[1]=marker
        pat.layerRadiusMM[1]=175
        pat.layerMoveMM[1]=[0,0,60]
        local changed=probe pat cam 20 mm folder output "edited"
        if pat.previewReusedChunks<1 or pat.previewUploads<1 or pat.previewUploads>=16 do throw "Incremental update"
        local half=(distance cam.pos cam.target.pos)*(tan (cam.fov/2))
        board.pos=[half,0,0]
        local edge=probe pat cam 20 mm folder output "edge"
        if edge[5]<=0 or edge[5]>=960 or pat.previewCulledChunks==0 do throw "Frustum rejection"
        board.pos=[0,0,0]
        local restored=probe pat cam 20 mm folder output "restored"
        format "GPU wire ticks % samples %\n" pat.wireGPUTicks pat.wireGPUSamples to:output
        pat.profileGPU=false
        if restored[5]!=960 do throw "Frustum reentry"
        -- Alternate the same distant camera motion in both modes. Exclude first evaluation.
        pat.layerType[1]=0
        board.width=10000*mm
        board.length=10000*mm
        pat.proxyLimit=10000
        cam.pos=[0,-2500,3500]*mm*50
        fn timedCamera obj mod1 cameraNode mode stepMM logFile=(
            mod1.viewportQuality=mode
            completeRedraw()
            windows.processPostedMessages()
            local elapsed=#()
            local frames=#()
            local motion=#()
            local redrawTimes=#()
            local messages=#()
            local clock=(dotNetClass "System.Diagnostics.Stopwatch").StartNew()
            for sample=1 to 3 do (
                local start=timeStamp()
                for step=1 to 12 do (
                    local before=clock.Elapsed.TotalMilliseconds
                    cameraNode.pos.x=(step-6)*stepMM
                    local moved=clock.Elapsed.TotalMilliseconds
                    completeRedraw()
                    local drawn=clock.Elapsed.TotalMilliseconds
                    windows.processPostedMessages()
                    local finished=clock.Elapsed.TotalMilliseconds
                    append motion (moved-before)
                    append redrawTimes (drawn-moved)
                    append messages (finished-drawn)
                    append frames (finished-before)
                )
                append elapsed ((timeStamp())-start)
            )
            sort elapsed
            for phase in #(motion,redrawTimes,messages) do (
                if phase.count!=36 do throw "Incomplete timing block"
                sort phase
                if phase[1]<0 do throw "Nonmonotonic timer"
            )
            format "Phase medians ms mode % move % redraw % messages % redrawP95 %\n" mode ((motion[18]+motion[19])/2.0) ((redrawTimes[18]+redrawTimes[19])/2.0) ((messages[18]+messages[19])/2.0) redrawTimes[35] to:logFile
            format "Frame samples ms mode % " mode to:logFile
            for value in frames do format "% " value to:logFile
            sort frames
            format "\nFrame stats mode % median % p95 % worst % ms\n" mode ((frames[18]+frames[19])/2.0) frames[35] frames[36] to:logFile
            format "Camera mode % 12 redraws median % ms, faces % instances % chunks %\n" mode elapsed[2] (snapshotAsMesh obj).numfaces mod1.previewInstances mod1.previewChunks to:logFile
        )
        timedCamera board pat cam 0 (mm*500) output
        timedCamera board pat cam 4 (mm*500) output
        if pat.previewInstances!=10000 or pat.previewChunks!=32 do throw "Large layout"
        pat.detailCacheMB=1
        local limited=probe pat cam (band*1.4) mm folder output "limited"
        if limited[1]!=1 do throw "Insufficient budget"
        pat.detailCacheMB=32
        local large=probe pat cam (band*1.4) mm folder output "large"
        if large[1]!=3 or pat.detailBufferInstances!=10000 do throw "Large detail"
        format "Detail camera benchmark\n" to:output
        timedCamera board pat cam 0 (mm*100) output
        timedCamera board pat cam 4 (mm*100) output
        if pat.previewLOD!=3 or pat.detailBufferInstances!=10000 do throw "Benchmark LOD"
        if not ((globalVars.get #TectonMotifs).clearCaches pat) do throw "Cache release"
        local rebuilt=probe pat cam (band*1.4) mm folder output "rebuilt"
        if rebuilt[1]!=3 or pat.detailUploads!=1 or pat.detailBufferInstances!=10000 do throw "Cache rebuild"
        if receding[1]!=3 or approaching[1]!=2 do throw "LOD hysteresis"
        -- Retain the multi-node baseline for comparison.
        local groupNodes=#(board)
        local mark=timeStamp()
        with redraw off (
            for index=2 to 10 do append groupNodes (copy board)
            for index=1 to 10 do (
                local x=((mod (index-1) 5)-2)*10100
                local y=if index<=5 then -5100 else 5100
                groupNodes[index].pos=[x,y,0]*mm
            )
        )
        local total=0
        for obj in groupNodes do total+=(snapshotAsMesh obj).numfaces
        format "Scale nodes % faces % host setup and snapshots ms %\n" groupNodes.count total ((timeStamp())-mark) to:output
        if total!=2000000 do throw "Scale mesh"
        clearSelection()
        local sceneView=probe pat cam (band*2.5) mm folder output "scale"
        local placements=0
        local memory=0
        for obj in groupNodes do (
            local layer=obj.modifiers[1]
            placements+=layer.detailBufferInstances
            memory+=layer.detailCacheKB
        )
        format "Scale instances % estimated detail KiB %\n" placements memory to:output
        if placements!=100000 do throw "Scale buffers"
        timedCamera board pat cam 4 (mm*100) output
        for index=2 to 10 do delete groupNodes[index]
        with redraw off (
            board.pos=[0,0,0]
            board.width=40000*mm
            board.length=25000*mm
            pat.edgeProfile=0
            pat.panelCacheMB=128
            pat.layerType[1]=6
        )
        mark=timeStamp()
        local original=snapshotAsMesh board
        format "Single cold % ms faces % verts % generation % us conversion % us cache KiB % panel KiB %\n" ((timeStamp())-mark) original.numfaces original.numverts pat.generationUS pat.conversionUS pat.meshCacheKB pat.panelCacheKB to:output
        flush output
        if original.numfaces!=1200000 or original.numverts!=800000 do throw "Single topology"
        local singleView=probe pat cam (band*5) mm folder output "single"
        if singleView[1]!=3 or pat.detailBufferInstances!=100000 do throw "Single detail"
        mark=timeStamp()
        marker.pos=[1000,1200,0]*mm
        local edited=snapshotAsMesh board
        format "Single edit % ms generation % us conversion % us reused vertices % faces % panels %\n" ((timeStamp())-mark) pat.generationUS pat.conversionUS pat.reusedVertices pat.reusedFaces pat.panelsReused to:output
        flush output
        if edited.numfaces!=1200000 or pat.reusedVertices<790000 or pat.reusedVertices>=800000 or pat.reusedFaces<1190000 or pat.reusedFaces>=1200000 do throw "Single edit reuse"
        format "Field samples reused % process conversion KiB %\n" pat.fieldSamplesReused pat.totalConversionKB to:output
        if pat.fieldSamplesReused<99900 or pat.totalConversionKB>262144 or pat.totalConversionKB<pat.meshCacheKB do throw "Spatial replay or conversion budget"
        format "Assembly pages reused % panel KiB %\n" pat.assemblyPagesReused pat.panelCacheKB to:output
        if pat.assemblyPagesReused<350 or pat.panelCacheKB>131072 do throw "Incremental assembly"
        if pat.panelsReused<99000 do throw "Single panel reuse"
        timedCamera board pat cam 4 (mm*100) output
        timedCamera board pat cam 0 (mm*100) output
        -- Reverse the order in a second pair to expose warm-up and order effects.
        timedCamera board pat cam 0 (mm*100) output
        timedCamera board pat cam 4 (mm*100) output
        if pat.previewLOD!=3 or pat.detailBufferInstances!=100000 do throw "Detail reentry"
        -- Alternate the order within each pair, keeping the viewport and scene fixed.
        for mode in #(0,4) do (
            pat.viewportQuality=mode
            completeRedraw()
            windows.processPostedMessages()
            local pairedClock=(dotNetClass "System.Diagnostics.Stopwatch").StartNew()
            local moving=#()
            local stationary=#()
            for pairIndex=1 to 24 do (
                for phase=1 to 2 do (
                    local change=(mod (phase+pairIndex) 2)==0
                    local pairTick=(dotNetClass "System.Diagnostics.Stopwatch").GetTimestamp()
                    local beginFrame=pairedClock.Elapsed.TotalMilliseconds
                    if change do cam.pos.x=((mod pairIndex 12)-6)*mm*100
                    completeRedraw()
                    local endDraw=pairedClock.Elapsed.TotalMilliseconds
                    windows.processPostedMessages()
                    local endFrame=pairedClock.Elapsed.TotalMilliseconds
                    local samples=if change then moving else stationary
                    append samples (endFrame-beginFrame)
                    format "Pair ticks %\n" pairTick to:output
                    format "Paired sample mode % pair % moving % draw % pump %\n" mode pairIndex change (endDraw-beginFrame) (endFrame-endDraw) to:output
                )
            )
            if moving.count!=24 or stationary.count!=24 do throw "Incomplete paired timings"
            sort moving
            sort stationary
            format "Paired median mode % moving % stationary % ms\n" mode ((moving[12]+moving[13])/2.0) ((stationary[12]+stationary[13])/2.0) to:output
        )
        -- Stationary control uses the same camera and message loop without a camera edit.
        local stationaryClock=(dotNetClass "System.Diagnostics.Stopwatch").StartNew()
        local stillDraw=#()
        local stillPump=#()
        for step=1 to 36 do (
            local t0=stationaryClock.Elapsed.TotalMilliseconds
            completeRedraw()
            local t1=stationaryClock.Elapsed.TotalMilliseconds
            windows.processPostedMessages()
            local t2=stationaryClock.Elapsed.TotalMilliseconds
            append stillDraw (t1-t0)
            append stillPump (t2-t1)
        )
        sort stillDraw
        sort stillPump
        format "Stationary redraw % messages % ms\n" ((stillDraw[18]+stillDraw[19])/2.0) ((stillPump[18]+stillPump[19])/2.0) to:output
        pat.viewportQuality=4
        pat.panelCacheMB=0
        local cold=snapshotAsMesh board
        if pat.meshCacheKB!=0 or cold.numfaces!=edited.numfaces or cold.numverts!=edited.numverts do throw "Single cache eviction"
        local changed=0
        for i=1 to edited.numverts do (
            if (getVert edited i)!=(getVert original i) do changed+=1
            if (getVert edited i)!=(getVert cold i) do throw "Single stale position"
        )
        if changed==0 do throw "Single missing edit"
        for i=1 to edited.numfaces do (
            if (getFace edited i)!=(getFace cold i) do throw "Single stale face"
        )
        format "Single verified % changed vertices against cold rebuild\n" changed to:output
        -- Saturate the shared conversion budget. A rejected cache must still
        -- produce a complete mesh and be able to reserve space after release.
        with redraw off (
            local retained=#()
            local spills=0
            local retry=undefined
            for slot=1 to 6 do (
                local slab=rectangle width:(40000*mm) length:(25000*mm)
                local layout=makePattern widthMM:95 depthMM:95 gapMM:5 panelCacheMB:1 viewportQuality:0 edgeProfile:0
                addModifier slab layout
                if (snapshotAsMesh slab).numfaces!=1200000 or layout.totalConversionKB>262144 do throw "Global conversion cap"
                if layout.meshCacheKB==0 then (
                    retry=slab
                    spills+=1
                ) else append retained slab
            )
            format "Conversion pressure retained % bypassed % KiB %\n" retained.count spills pat.totalConversionKB to:output
            flush output
            if spills<1 or retained.count<1 do throw "Conversion pressure"
            local released=retained[1]
            released.modifiers[1].panelCacheMB=0
            if (snapshotAsMesh released).numfaces!=1200000 or released.modifiers[1].meshCacheKB!=0 do throw "Release reservation"
            retry.modifiers[1].thicknessMM=27
            if (snapshotAsMesh retry).numfaces!=1200000 or retry.modifiers[1].meshCacheKB==0 do throw "Reclaim reservation"
        )
        format "TECTON_PASS nitrous\n" to:output
    ) catch (format "FAILED %\n" (getCurrentException()) to:output)
    close output
)
