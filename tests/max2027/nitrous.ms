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
        local makePattern=globalVars.get #TectonFloor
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
        local a=openBitmap (folder+"\\mapped.png")
        local b=openBitmap (folder+"\\reference.png")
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
        format "Checker red % green % mean RGB error %\n" red green meanError to:output
        if red<100 or green<100 or meanError>12 do throw "Material and UV appearance"
        pat.detailCacheMB=32
        local multi=multiMaterial numsubs:2
        multi[1]=material1
        board.material=multi
        local safe=probe pat cam (band*0.45) mm folder output "multi"
        if safe[1]!=1 do throw "Multi-material native fallback"
        board.material=undefined
        pat.uvMode[1]=0
        pat.uvMode[4]=0
        board.width=3175*mm
        local clipped=probe pat cam (band*0.45) mm folder output "clipped"
        if clipped[1]!=3 or pat.detailPrototypes<2 do throw "Distinct clipped prototype"
        board.width=3200*mm
        pat.proxyLimit=960
        local dense=probe pat cam 20 mm folder output "dense"
        if dense[5]!=960 or pat.previewChunks!=16 do throw "Dense instance count"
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
            for sample=1 to 3 do (
                local start=timeStamp()
                for step=1 to 12 do (
                    cameraNode.pos.x=(step-6)*stepMM
                    completeRedraw()
                    windows.processPostedMessages()
                )
                append elapsed ((timeStamp())-start)
            )
            sort elapsed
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
        format "TECTON_PASS nitrous\n" to:output
    ) catch (format "FAILED %\n" (getCurrentException()) to:output)
    close output
)
