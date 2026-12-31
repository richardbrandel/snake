# Assets

One line per third-party asset: file, source URL, author, licence, use. If a line cannot
be completed, the asset is not used.

| file | source | author | licence | used in |
|---|---|---|---|---|
| `Source/Snake/SnakeAnatomy.h`, `SnakePawn.cpp`, `SnakeFixtures.cpp` procedural mesh geometry | authored in this project for the realism rewrite | this project | project-owned | continuous snake and hollow fixtures; no external models |
| `Content/SnakeSurface/*` (generation pending verification) | original `character-library/tools/build_snake_surfaces.py` | this project | project-owned | plaster, ceramic, wood, steel, cloth |
| `Content/Characters/SnakeCast/**` (generation/integration in progress) | canonical Character Library roster: 14 distinct engine MetaHuman presets and optional grooms; same Epic content as below | Epic Games + project edits | Unreal Engine / MetaHuman terms | new nine-room cast; replaces mannequin visuals after validation |
| SnakeCast per-character `Animation/Idle` and `Animation/Jog` (generation pending) | existing local Mixamo source clips below, retargeted per body by `finish_snake_cast.py` | Adobe Mixamo | same Mixamo terms as source clips below | new cast idle and retreat; no new external animation downloads |
| `Content/Characters/Mannequins/**` (SKM_Manny_Simple, SKM_Quinn_Simple, animations, materials, physics asset) | `/data/UnrealEngine/Templates/TemplateResources/High/Characters/Content/Mannequins` (Epic Games UE 5.8 template resource) | Epic Games | Unreal Engine EULA (use within UE projects) | 13 of 14 victims (all except Maya) |
| `/Engine/BasicShapes/{Cube,Sphere,Cylinder,Cone,Plane}.uasset` and `BasicShapeMaterial` | Unreal Engine 5.8.3 installation | Epic Games | Unreal Engine EULA | all level geometry |
| `assets/snake_icon.png` | generated in this repo by `tools/make_icon.py` | this project | CC0 | desktop icon and launcher |
| procedural screams, yelps, chomp and sewer drone | generated at runtime in `Victim.cpp` / `SnakeWorld.cpp` | this project | CC0 | victim panic/bite, ambience |
| `Content/Characters/Maya/**` — BP_Maya, body/face/outfit meshes, grooms, textures, materials, MetaHuman skeleton/ABPs (447 MB) | copied from the standalone `character-library` repo (built there from the engine `Aera` preset and the DefaultGarment/BobStraight optional content) | Epic Games content + character-library edits | Epic's MetaHuman / Unreal Engine terms; same licence rows as the library (`character-library/docs/ASSETS.md`) | Maya, the Kitchen woman |
| `/Game/Characters/Maya/Animation/Retargeted/Mixamo_Unarmed_Idle_WithSkin_Anim` | Mixamo "Unarmed Idle" (Without Skin, plus the with-skin X Bot source used for retargeting), retargeted in character-library | Animations by Adobe Mixamo | Adobe Mixamo terms; free use in projects, not standalone redistribution — confirm current terms before shipping | Maya's idle |
| `/Game/Characters/Maya/Animation/Retargeted/Mixamo_Jogging_WithSkin_Anim` | Mixamo "Jogging" (With Skin, In Place), retargeted in character-library | Adobe Mixamo | same Mixamo terms | Maya's panic jog |
| `/Game/Characters/Maya/Animation/Retargeted/Mixamo_Death_WithSkin_Anim` | Mixamo "Death" / "Death From Standing Idle" (With Skin), retargeted in character-library | Adobe Mixamo | same Mixamo terms | Maya's bite reaction |

No ripped game assets and no non-commercial licences. The Maya MetaHuman and three
Mixamo clips are the first third-party downloads; their rows above (and the more detailed
manifest in `character-library/docs/ASSETS.md`) are the licence record. If a real texture
pack or another character is added, add its row before importing it.
