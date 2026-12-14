# Compatibility with Ares, Phobos and other mods

ObjectInfo hooks into `gamemd.exe` 1.001. Some of those addresses are also used by
Ares, Phobos, Kratos and CnCNet-Spawner.

## Known conflicts

| Address | ObjectInfo use | Conflict |
|---|---|---|
| `0x4F4583` | Draw on top | Ares, Kratos, Phobos use the same address. |
| `0x7264C0` | Trigger event registration | Phobos uses a full function replacement at a nearby address; combined loading was not tested. |
| `0x692F85`, `0x69300B`, `0x6931A5`, `0x693268` | Trigger debug hooks | No registry data; nearby CnCNet-Spawner hooks exist. |
| `0x726564`, `0x7265D1`, `0x726720` | Trigger debug hooks | No registry data; nearby Phobos hooks exist. |

## Practical rule

ObjectInfo may load together with Ares, Phobos, Kratos and DynamicPatcher.
Hook address conflicts are documented above and should be resolved technically
(for example by combining hooks or using a loader that supports shared addresses),
not by forbidding joint use. Use a separate game folder only when a conflict
cannot be resolved for a given setup.
