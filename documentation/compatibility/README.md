# Compatibility

What React Native 0.87.1 offers and how much of it works in Godot, one row per style, export, renderer
method and platform:

- `supported`: works as in React Native.
- `adapted for Godot`: works with the differences its row describes.
- `unsupported by design`: won't work, for the reason its row gives.
- `pending`: doesn't work yet; its row links to an entry of the [unscheduled work](unscheduled.md).

Every supported or adapted row links to the test or image that proves it, most of them listed under
[test coverage](test-coverage.md). `scripts/check_matrices.py` checks these rules and the totals:

| Matrix | supported | adapted for Godot | unsupported by design | pending |
|---|---|---|---|---|
| [apis](apis.md) | 43 | 15 | 7 | 6 |
| [components](components.md) | 17 | 10 | 6 | 4 |
| [ecosystem](ecosystem.md) | 12 | 0 | 0 | 0 |
| [fabric-methods](fabric-methods.md) | 26 | 0 | 2 | 0 |
| [platforms](platforms.md) | 3 | 1 | 0 | 4 |
| [styles](styles.md) | 56 | 2 | 2 | 2 |
| [styles](styles.md) | 56 | 2 | 2 | 2 |