# ADR 015 • Finish generated rims and preview CPU geometry

Accepted for development v11.

The panel generator owns the clipped footprint and knows which edges bound holes. Build mitered bands there to avoid chamfering hidden triangulation diagonals. Bound the inset by testing signed triangle areas across the full sweep and reducing the requested width and drop together. Leave unsafe profiles sharp. Keep captured geometry intact. Use a signed cap chart hint for the rim, preserving positive UV winding. Retain the existing per-panel material draw.

After placement, bound face adjacency work and assign compatible smoothing bits per solid. Exhausting 32 bits can leave a crease. Explicit normals use corner-angle weighting and independent face bias. The adapter rotates normals into the selected plane and publishes MeshNormalSpec with the normal support flag and TriObject normal extension. No new dependencies.

Version 11 removes the original influence slots and evaluation pass. IDs 14–24 stay unused. No older scene migration is promised. Profile and shading settings occupy IDs 66–74 on the modifier. Motif preset files do not store these settings.

Qt edits local drafts. A modifier atomically publishes owned input coordinates and settings with a node handle. The dialog resolves references on the host thread, runs the same CPU generator on bounded inputs and draws a depth-buffered preview. No preview writes to the modifier. This avoids separate schematic implementations of clipping and layer math. Large selections and image decoding can still pause the dialog. Measure latency before introducing asynchronous generation.
