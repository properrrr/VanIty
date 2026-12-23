#pragma once
namespace vanity_focus {
inline bool accept_apply(bool cancelled,bool editor_is_foreground){return !cancelled&&editor_is_foreground;}
inline bool allow_tick(bool game_or_editor_foreground,bool explicit_commit){return game_or_editor_foreground||explicit_commit;}
}
