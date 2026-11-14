# Assets

One line per third-party asset: file, source URL, author, licence, use. If a line cannot
be completed, the asset is not used.

| file | source | author | licence | used in |
|---|---|---|---|---|
| `Content/Characters/Mannequins/**` (SKM_Manny_Simple, SKM_Quinn_Simple, animations, materials, physics asset) | `/data/UnrealEngine/Templates/TemplateResources/High/Characters/Content/Mannequins` (Epic Games UE 5.8 template resource) | Epic Games | Unreal Engine EULA (use within UE projects) | all 14 victims |
| `/Engine/BasicShapes/{Cube,Sphere,Cylinder,Cone,Plane}.uasset` and `BasicShapeMaterial` | Unreal Engine 5.8.3 installation | Epic Games | Unreal Engine EULA | all level geometry |
| `assets/snake_icon.png` | generated in this repo by `tools/make_icon.py` | this project | CC0 | desktop icon and launcher |
| procedural screams, yelps, chomp and sewer drone | generated at runtime in `Victim.cpp` / `SnakeWorld.cpp` | this project | CC0 | victim panic/bite, ambience |

No third-party downloads, no ripped game assets, no non-commercial licences. If a real
character or texture pack is added later, add its row before importing it.
