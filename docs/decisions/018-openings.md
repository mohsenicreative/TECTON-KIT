# ADR 018 • Cut the developed domain and separate editor lifetime from rollouts

Accepted for development v14.

The CPU opening pass takes owned rings, dimensions and clearances. It normalizes input, offsets supporting lines, replaces bottom spans with door notches and inserts interior holes. It validates the combined domain before placement. A door touching the lower boundary cannot be represented as a hole under the existing planar contract. We reject ambiguous intersections instead of introducing a general Boolean dependency. The existing polygon, extrusion, UV and sweep stages handle the result. See the [limits](../openings.md).

The Max parameter block adds fixed tabs for sixteen openings, referenced shapes and two global clearances. Profiles use local XY with explicit placement to avoid projecting a world shape onto an ambiguous branch of a curved wall. The adapter samples the references at evaluation time. The CPU never receives a scene pointer.

The viewport draft flag is persistent. RenderBegin and RenderEnd switch detail and invalidate dependent meshes following the Max SDK Optimize sample. Downstream modifiers and mesh snapshots see the simplified viewport mesh outside rendering. Leave this option off for topology-dependent work.

The rollout queues editor launch after its command returns. Each Qt editor uses a nonmodal window with a scoped event loop for its draft and a transient owner. The host resolves the original modifier and parameter block by animation handles. Selection changes cannot redirect the edit to a different modifier. Max pick mode returns a node handle to a live dialog. One editor at a time avoids competing drafts. Native file dialogs and confirmations can still be modal.

The Max SDK ref.h comment about TestForLoop conflicts with the shipped selmod and clstnode examples and the MAXScript DependencyLoopTest implementation. Use REF_SUCCEED for valid references. The layer Batch fixture exercises the same commit function as the editor through TectonMotifs.copyLayers, including a rejected cycle. Test both outcomes on future SDK versions.
