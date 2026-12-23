#pragma once
#include "bridge.hpp"

// Scarlett 1.0.2.1: PAD::DISABLE_CONTROL_ACTION(padIndex, actionHash, true).
// Input action hashes (not GTA V numeric control indices).
// Native: https://hexm.net/gta6-nativedb/pad/disable_control_action/
// Actions: https://six.mics.dev/extras/controls
// The action state is frame-local. Never globally disable keyboard input,
// freeze the ped/vehicle, or send ENABLE_CONTROL_ACTION on close.
namespace vanity_controls {
constexpr unsigned long long disableAction = 0xF863094301664992ULL;
constexpr unsigned exitAction = 0xFEFAB9B4u;
constexpr unsigned mapAction = 0xE31C6A41u; // INPUT_MAP
constexpr unsigned frontendSelectAction = 0x171910DCu; // INPUT_FRONTEND_SELECT
constexpr unsigned frontend[] = {
  0xD82E0BD2u, 0x4A903C11u, 0xC7B5340Au, 0x156F7119u,
  mapAction, frontendSelectAction
};
constexpr unsigned actions[] = {
  exitAction, // INPUT_VEH_EXIT -- protect this first; failure is fatal.
  0xCEFD9220u, // INPUT_ENTER
  0x5B9FD4E2u, 0x6E1F639Bu, // vehicle accelerate, brake
  0xF1E2852Cu, 0x8A81C00Cu, 0x9DF54706u, 0x97A8FD98u,
  0xDEBD7EF6u, 0x16D73E1Du, // vehicle movement axes/directions
  0xB9F544B0u, 0xD1887B3Fu, 0x3BD38D43u, 0x07D1654Cu, 0x6E3C3649u,
  0x31CBD5FDu, // car-specific driving + boost
  0x65D24C98u, 0xCE668FEDu, 0x63A0D258u, // handbrake, horn
  0xF1301666u, 0xDE54E22Bu, 0x1036A436u, 0xC870B7EDu, // lights
  0x22E0F7E7u, 0x9785CE13u, 0xF7FA2DDCu, 0x0A94C4FFu, // radio
  0xFCCCCBD8u, 0xC7083798u, 0x3E7CF9A4u, 0x5B3690F2u, // vehicle menu, shuffle, roof, duck
  0x07CE1E61u, 0xF84FA74Fu, 0xD7CAFCEFu, 0xF4330038u, 0x6777B840u, 0x5572F386u,
  0x3E99917Eu, 0xE3B41DAEu, 0xE30CD707u, // attack/aim/melee/reload
  0x4D8FB4C1u, 0xFDA83190u, 0x7065027Du, 0xB4E465B4u, 0x8FD015D8u, 0xD27782E3u,
  0x8FFC75D6u, 0xD9D0E1C0u, 0xDB096B85u, 0xDE794E3Eu, // ped movement
  0xB73BCA77u, 0xF19BE385u, 0xB28318C0u, 0x5482C195u, // context
  0x4CF871D0u, 0xAC4BD4F1u, 0x80F28E95u, 0xF72F6DE8u, // phone, wheel, player menu, character switch
  0x7F8D09B8u, 0x098C0832u, 0x9EFB5650u, 0xA987235Fu, 0xD2047988u, // camera
  0xD82E0BD2u, 0x4A903C11u, 0xC7B5340Au, 0x156F7119u, // pause, accept, cancel
  mapAction, frontendSelectAction // map and View/Touchpad frontend selection
};
inline int disable(const v59::Host* host,unsigned pad,unsigned action){
  v59::Native n{};
  n.arg_count=3;n.args[0]=pad;n.args[1]=action;n.args[2]=1;
  return v59::invoke(host,disableAction,n);
}
}
inline bool suppressGameplay(const v59::Host* host){
  using namespace vanity_controls;
  if(!host||!host->invoke_native)return false;
  if(disable(host,0,exitAction)!=0)return false;
  // Additional actions are best-effort; their availability may vary.
  for(unsigned i=1;i<sizeof(actions)/sizeof(actions[0]);++i)disable(host,0,actions[i]);
  // Frontend input is also dispatched through pad 2 in scripts.
  for(unsigned action:frontend)disable(host,2,action);
  return true;
}
