# C++ to C names

The rules in AGENTS.md give most names. This file lists the names and
signatures that the rules do not make obvious. The headers in `src/` are
the full API: when this file and a header do not agree, the header is
correct.

## General

- Private C++ members that are functions or static data (`pb::demo_mode`,
  `render::repaint`, `TTextBox::Draw`) are `static` in the `.c` file and
  are not in the header. Private fields stay in the structs.
- Static timer callbacks of classes are public functions:
  `TBlocker_TimerExpired(int timerId, void *caller)`.
- A virtual function that is not overridden uses the base function in the
  vtbl. Slot functions take the pointer type of the slot (for example
  `TPinballComponent *self`) and cast it to their own class.
- `bool` returns and parameters are `int`. `MessageCode`, `Msg`,
  `GameBindings` and the other enum parameters are `int`.

## Virtual functions

| C++ | C |
|---|---|
| `comp->Message(c, v)` | `COMP_MESSAGE(comp, c, v)` |
| `comp->port_draw()` | `COMP_PORT_DRAW(comp)` |
| `comp->get_coordinates()` | `COMP_GET_COORDINATES(comp)` |
| `comp->Collision(...)` | `COMP_COLLISION(comp, ball, next, dir, dist, edge)` |
| `comp->FieldEffect(ball, v)` | `COMP_FIELD_EFFECT(comp, ball, v)` |
| `group->Reset()` (TLightGroup) | `COMP_RESET(group)` |
| `delete comp` | `comp_delete(comp)` |
| `dynamic_cast<TLight*>(c)` | `COMP_AS(c, KIND_TLight, TLight)` |
| `edge->EdgeCollision(ball, d)` | `EDGE_COLLISION(edge, ball, d)` |
| `edge->port_draw()` | `EDGE_PORT_DRAW(edge)` |
| `edge->place_in_grid(aabb)` | `EDGE_PLACE_IN_GRID(edge, aabb)` |
| `edge->FindCollisionDistance(r)` | `EDGE_FIND_COLLISION_DISTANCE(edge, &r)` |
| `delete edge` | `edge_delete(edge)` |
| `TBall` as `TEdgeSegment*` | `&ball->EdgeSeg`; back: `BALL_FROM_EDGE(edge)` |

The macros evaluate `comp` and `edge` twice. `kind_derives(kind, base)`
tests the class tree; `comp_is_kind(comp, kind)` is the dynamic_cast test.

Classes with a destroy function of their own: TPinballComponent,
TCollisionComponent, TPinballTable, TTableLayer, TComponentGroup, TFlipper,
TLightGroup (frees `List`), TLightBargraph, TTextBox. The others use the
destroy of their base in their vtbl. Classes without virtual functions
have `Class_destroy` and `Class_delete`: EntryData, GroupData, DatFile,
gdrv_bitmap8, zmap_header_type, render_sprite, TEdgeManager,
TTextBoxMessage.

## Names over 31 characters

| C++ | C |
|---|---|
| `MessageCode::TLightFlasherStartTimedThenStayOn` | `MC_TLightFlashTimedThenStayOn` |
| `MessageCode::TLightFlasherStartTimedThenStayOff` | `MC_TLightFlashTimedThenStayOff` |
| `MessageCode::TLightGroupLightShowAnimation` | `MC_TLightGroupLightShowAnim` |
| `MessageCode::TLightGroupRandomAnimationSaturation` | `MC_TLightGroupRandomAnimSat` |
| `MessageCode::TLightGroupRandomAnimationDesaturation` | `MC_TLightGroupRandomAnimDesat` |
| `MessageCode::TLightGroupOffsetAnimationForward` | `MC_TLightGroupOffsetAnimFwd` |
| `MessageCode::TLightGroupOffsetAnimationBackward` | `MC_TLightGroupOffsetAnimBack` |
| `MessageCode::TLightGroupRestartNotifyTimer` | `MC_TLightGroupRestartNotifyTmr` |
| `MessageCode::TComponentGroupResetNotifyTimer` | `MC_TCompGroupResetNotifyTimer` |
| `Msg::Menu1_UseMaxResolution_640x480` (800x600, 1024x768) | `Msg_Menu1_MaxRes_640x480` (...) |
| `TPinballComponent::get_coordinates` | `TPinballComponent_get_coords` |
| `TCollisionComponent::DefaultCollision` | `TCollisionComponent_DefaultColl` |
| `TEdgeManager::FindCollisionDistance` | `TEdgeManager_FindCollDistance` |
| `TFlipperEdge::FindCollisionDistance` | `TFlipperEdge_FindCollDistance` |
| `TFlipperEdge::flipper_angle_delta` | `TFlipperEdge_flip_angle_delta` |
| `TLightGroup::reschedule_animation` | `TLightGroup_reschedule_anim` |
| `TLightBargraph::BargraphTimerExpired` | `TLightBargraph_TimerExpired` |
| `TComponentGroup::NotifyTimerExpired` | `TComponentGroup_NotifyTimerExp` |
| `TPinballTable::replay_timer_callback` | `TPinballTable_replay_timer_cb` |
| `loader::query_float_attribute` (4 args) | `loader_query_float_attr_def` |
| `control::DeploymentChuteToEscapeChuteOneWayControl` | `DeplChuteToEscapeChuteControl` (static) |
| `control::DeploymentChuteToTableOneWayControl` | `DeplChuteToTableOneWayControl` (static) |
| `control_bumber_target_lights_tag` | `control_bumber_tgt_lights_tag` (static) |
| `control_ramp_bmpr_inc_lights_tag` | `control_ramp_bmpr_inc_lts_tag` (static) |
| `control_top_circle_tgt_lights_tag` | `control_top_circle_tgt_lts_tag` (static) |

## Other renames

| C++ | C |
|---|---|
| `high_score::show_high_score_dialog` | `high_score_show_dialog` |
| `high_score::show_and_set_high_score_dialog` | `high_score_show_and_set_dialog` |
| `high_score::RenderHighScoreDialog` | `high_score_RenderDialog` (calls `plat_high_score_dialog`) |
| `high_score::clear_table` (private) | `high_score_clear_table` (public) |
| `translations::GetTranslation` | `translations_GetTranslation(int)` |
| `Sound::X`, `midi::X` | `sound_X`, `midi_X` (do nothing) |
| `Sound::MixRate` | `SOUND_MIX_RATE` |
| `winmain::X` | `game_X` (`game_single_step`, `game_HandleGameBinding`...) |
| `ColorRgba{r,g,b,a}` | `COLOR_RGBA(r, g, b, a)` |
| `ColorRgba::Black()` ... `Blue()` | `COLOR_BLACK` ... `COLOR_BLUE` |
| `c.GetRed()`, `c.SetRed(v)` (all 4) | `COLOR_GET_R(c)`, `COLOR_SET_R(c, v)` |
| `TPlunger::PullbackTimer_` (field) | same; `TPlunger_PullbackTimer` is the callback |
| `RectF::Merge` | `RectF_Merge(RectF *self, RectF aabb)` |
| `operator==` / `!=` of vector2 | `vector2_eq`, `vector2_ne` |
| `GameInput{type, value}`, `==` | `GameInput_make(type, value)`, `GameInput_eq(a, b)` |
| `dat8BitBmpHeader::IsFlagSet` | macro `dat8BitBmpHeader_IsFlagSet(hdr, flag)` |

## Overloads

| C++ | C |
|---|---|
| `maths::cross(v3, v3, dst)` / `cross(v2, v2)` | `maths_cross_v3` / `maths_cross_v2` |
| `maths::magnitudeSq(vector2)` / `(vector2i)` | `maths_magnitudeSq_v2` / `_v2i` |
| `maths::vector_sub(v2, v2)` / `(v3, v3)` | `maths_vector_sub_v2` / `_v3` |
| `proj::xform_to_2d(vector3)` / `(vector2)` | `proj_xform_to_2d_v3` / `_v2` |
| `timer::kill(int)` / `kill(callback)` | `timer_kill` / `timer_kill_cb` |
| `gdrv::fill_bitmap(..., uint8_t)` / `(..., ColorRgba)` | `gdrv_fill_bitmap` / `gdrv_fill_bitmap_rgba` |
| `gdrv_bitmap8(w, h)` / `(w, h, indexed)` / `(w, h, indexed, bmpBuff)` | `gdrv_bitmap8_new(w, h, 1, 1)` / `(w, h, indexed, 1)` / all 4 |
| `gdrv_bitmap8(const dat8BitBmpHeader&)` | `gdrv_bitmap8_new_hdr(const dat8BitBmpHeader *)` |
| `TPinballTable::find_component(name)` / `(int)` | `TPinballTable_find_component` / `_find_component_i` |
| `TPinballTable::BallCountInRect(rect)` / `(pos, margin)` | `TPinballTable_BallCountInRect` / `_BallCountInRect2` |
| `TLine(..., x0, y0, x1, y1)` / `(..., start, end)` | `TLine_new`, `TLine_init` / `TLine_new_v`, `TLine_init_v` |
| `TRollover(table, g)` / `(table, g, createWall)` (protected) | `TRollover_new`, `TRollover_init` / `TRollover_init_base` |

## Changed signatures

- References are pointers: `maths_SinCos(angle, &s, &c)`,
  `control_UnstuckBall(TBall *, int)`, `TBall_already_hit(ball, edge)`.
- `TEdgeManager_NormalizeBox` / `DeNormalizeBox` take and return `vector2`
  by value, as in C++.
- `loader_query_float_attr_def(g, off, first, defVal)`: C++ returned NAN on
  an error. C returns `defVal` when the attribute is not found, else 0.0f
  after `loader_error`. Never NAN.
- `pb_SelectDatFile(const char **paths, int count)`.
- `pb_make_path_name(name)` returns a `char *` from `xmalloc`: free it.
- `pb_ShowMessageBox(title, message)`: no flags. It calls
  `plat_message_box`.
- `pb_PushCheat(const char *)`, `pb_get_rc_string(int)` returns
  `const char *`.
- `options_MapGameInput(GameInput key, int *bindings)` writes the bindings
  into `bindings` (room for `GameBindings_Max`) and returns the count.
- `options_GetSetting(key, def)` returns `const char *` owned by options.c
  (valid until the next `options_SetSetting` of that key). Copy it.
- `TTextBox_Clear(self, lowPriorityOnly)`,
  `TTextBox_Display(self, text, time, lowPriority)`: no default arguments.
- `partman_load_records(name, int fullTiltMode)`.
- `fullscrn_SetWindowSize(w, h)` (new): the front end gives the window
  size. `fullscrn_window_size_changed()` uses it.
- `render_ClearDirty()`, `render_SetFullDirty()` (new), and
  `render_DirtyRects[]`, `render_DirtyCount`, `render_FullDirty`. The GDI
  functions of render are gone.

## Containers

| C++ | C |
|---|---|
| `std::vector<T*>` fields (ComponentList, BallList, FlipperList, EdgeList, List, Entries, Groups, EdgeBox lists) | `ptrvec`: `v.items[i]` (cast), `v.count`, `ptrvec_push`, `ptrvec_erase`, `ptrvec_remove`, `ptrvec_find`, `ptrvec_free` |
| `std::vector<SpriteData>*` ListBitmap | `SpriteDataList *` (NULL: none): `Items`, `Count`; `SpriteDataList_new`, `SpriteDataList_push(list, item)`, `SpriteDataList_delete` |
| `std::vector<render_sprite*>*` OccludedSprites | `ptrvec *` (xmalloc) or NULL |
| `std::reference_wrapper<TSink*>` WormholeSinkArray | `component_tag *`: `(TSink *)control_WormholeSinkArray[i]->Component` |
| `std::vector<GameBindings>` from MapGameInput | `int bindings[GameBindings_Max]` + count |
| `high_score::ScoreQueue` | static array and count in highscor.c |
| `std::vector<const char*>` search paths | `const char **` + count |

A zeroed `ptrvec` (from `xcalloc`) is a valid empty list.

## Strings

| C++ | C | Owner |
|---|---|---|
| `GroupData::GroupName` | `char *` (xstrdup) or NULL | GroupData_delete frees it |
| `DatFile::AppName`, `Description` | `char *` (xstrdup) or NULL | DatFile_delete |
| `pb::DatFileName`, `pb::BasePath` | `char *` (xstrdup); NULL before SelectDatFile | pb.c |
| `TTextBoxMessage::Text` | `char *` (xmalloc) | TTextBoxMessage_destroy |
| `pb::make_path_name()` result | `char *` (xmalloc) | the caller |
| local `std::string` | a `char` buffer big enough, or xmalloc + free | |

## component_tag (control.c)

`component_tag_base` and `component_tag<T>` are one struct
`{const char *Name; int Kind; TPinballComponent *Component;}`. A tag is
`static component_tag control_lite1_tag = {"lite1", KIND_TLight, NULL};`.
The C++ references `TLight*& lite1 = control_lite1_tag.Component;` become
`#define lite1 ((TLight *)control_lite1_tag.Component)`. `SetComponent`
stores the component only when `kind_derives(comp->vt->kind, tag->Kind)`.
`component_info.Tag` is a `component_tag *`. Only the functions in
control.h are public; all other control functions are static in control.c
with their C++ names (no prefix).

## DAT file data in memory (grpdata.h)

partman.c decodes the fields when it loads them: ShortValue and ShortArray
become `i16` arrays, FloatArray a `float` array, Palette a `ColorRgba`
array, Bitmap8bit a `gdrv_bitmap8 *`, Bitmap16bit a `zmap_header_type *`.
So `(i16 *)field`, `(float *)field`, `(vector3 *)floatArr` and
`(ramp_plane_type *)` casts of field buffers stay valid. `FieldSize` stays
the byte size in the file. The file headers (datFileHeader,
dat8BitBmpHeader, dat16BitBmpHeader, MsgFont, WaveHeader) are read from
bytes at the `*_OFS_*` offsets in partman.h, grpdata.h and loader.h.
`DatFile_Finalize` reads the message font from `msgfont_data` (msgfont.h)
instead of the Win32 resource.

## Win32 parts that are gone

| C++ | C |
|---|---|
| `MessageBox` | `plat_message_box(title, text)`, `plat_confirm(title, text)` |
| `SetWindowText` (wintext::SetText on the main window) | `plat_set_title(text)` |
| high score dialog (DialogBoxParam) | `plat_high_score_dialog(position, name, size, score)` |
| `winmain::RequestQuit` / `PostQuitMessage` | `game_request_quit()` -> `plat_request_quit()` |
| `fullscrn::enableFullscreen` / `disableFullscreen` | `plat_set_fullscreen(on)` |
| `winmain::MainWindow`, `Instance`, `wintext::*` | gone |
| `splash::*` (load progress window) | gone: drop the calls |
| `options` control dialog | gone: `options_ShowControlDialog` does nothing |
| `translations` languages | gone: English only |
| `pb::TextBoxColor` (`COLORREF`) | `ColorRgba` |
| `TTextBox::DrawSystemText` (system font) | gone: always the bitmap font |
