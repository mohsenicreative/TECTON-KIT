# ADR 004 • A native parametric object for the first grid

Accepted for the Max 2027 development build.

This grid is fully specified by six values and a node transform. A SimpleObject2 geometry object can be created without an input shape and can participate in a modifier stack. Use a .dlo with one ClassDesc2 and a versioned, auto-constructed IParamBlock2. A standard Max resource rollout avoids another Qt build dependency. A path-driven wall may still justify a modifier.

Keep the host class ID (165398483, 1636630749), internal name TectonPanelGrid and reference 0 stable. Block 0, version 1 uses IDs 0–5 for columns, rows, widthMM, depthMM, thicknessMM and gapMM in that order. Persist explicit millimetres as floats, separate from host display settings. The dimensions describe physical panels, while node scaling remains a user transform. No cross-version migration or rescale-world-units policy has been tested. Preserve old IDs and test migration before changing this format.

For now, cap both counts at 128 and bound lengths to keep float positions useful and interactive allocation modest. Convert the CPU mesh inside BuildMesh, check the resulting dimensions and gaps, and clear the mesh on failed evaluation. Cache only for the intersection of parameter validity intervals. No asynchronous host access. Keep this adapter behind the TECTON_MAX2027 option so ordinary builds never require Autodesk headers or libraries.

Use the SDK-selected v143 14.38.33130 through the installed toolchain that provides it. Validate with the [Batch workflow](../max2027.md). Do not infer compatibility with other host versions or newer toolsets.
