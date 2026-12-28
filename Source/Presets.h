#pragma once
#include "Params.h"
#include <vector>

namespace mt {
// Cada preset parte de los valores por defecto y cambia los parámetros listados.
// La tonalidad (Key/Scale) y el volumen de salida NO se tocan al cargar: dependen de la canción.
struct Preset { const char* name; const char* tags; std::vector<std::pair<int, float>> values; };

inline const std::vector<Preset>& factoryPresets() {
    static const std::vector<Preset> list = {
     { "TOP VOCAL - MODERN", "TOP|VOCAL", {} },
     { "VOCAL - SMOOTH POP", "TOP|VOCAL|POP", {{p_tuneRetune,35},{p_compRatio,2.5f},{p_eqAir,3},{p_eqLowMid,-2},{p_revType,2},{p_revDecay,1.6f},{p_revMix,22},{p_dlyMix,12}} },
     { "RAP - HARD CLEAN", "TOP|RAP", {{p_gateThresh,-40},{p_gateRange,-40},{p_tuneOn,0},{p_compThresh,-22},{p_compRatio,5},{p_compAttack,6},{p_compRelease,80},{p_compMakeup,5},{p_eqLowMid,-3},{p_eqHighMid,2.5f},{p_stWidth,100},{p_revType,1},{p_revDecay,0.6f},{p_revMix,7},{p_dlyOn,0}} },
     { "TRAP - WIDE VOCAL", "TOP|TRAP", {{p_tuneRetune,5},{p_tuneHumanize,10},{p_compThresh,-22},{p_compRatio,4},{p_compMakeup,4},{p_eqAir,3.5f},{p_stWidth,160},{p_revDecay,2.6f},{p_revMix,22},{p_dlyDiv,1},{p_dlyMix,24},{p_dlyFeedback,40}} },
     { "REGGAETON - MAIN VOCAL", "TOP|REGGAETON", {{p_tuneRetune,8},{p_tuneHumanize,15},{p_compThresh,-21},{p_compRatio,4},{p_compAttack,10},{p_compMakeup,4},{p_eqLowCut,100},{p_eqLowMid,-2.5f},{p_eqHighMid,2},{p_eqAir,3},{p_revType,2},{p_revDecay,1.3f},{p_revMix,16},{p_dlyDiv,2},{p_dlyMix,14}} },
     { "REGGAETON - BRIGHT", "REGGAETON", {{p_tuneRetune,6},{p_compRatio,4},{p_compMakeup,4},{p_eqLowCut,110},{p_eqHighMid,3},{p_eqHigh,3},{p_eqAir,4},{p_deThresh,-30},{p_deRatio,3},{p_revType,2},{p_revMix,15}} },
     { "R&B - SOULFUL", "TOP|R&B", {{p_tuneRetune,45},{p_tuneHumanize,60},{p_compRatio,2.5f},{p_compAttack,25},{p_compRelease,200},{p_eqLow,1.5f},{p_eqHighMid,-1},{p_eqAir,2},{p_revDecay,2.4f},{p_revMix,28},{p_revPre,35},{p_dlyDiv,5},{p_dlyMix,13}} },
     { "MALE VOCAL - RADIO", "MALE VOCAL|VOCAL", {{p_eqLowCut,80},{p_eqLow,-1},{p_eqLowMid,-2.5f},{p_eqHighMid,3},{p_compThresh,-23},{p_compRatio,4},{p_compMakeup,5},{p_deFreq,5200},{p_revType,1},{p_revMix,10},{p_dlyOn,0}} },
     { "FEMALE VOCAL - AIRY", "FEMALE VOCAL|VOCAL", {{p_eqLowCut,120},{p_eqLowMid,-1.5f},{p_eqHigh,2},{p_eqAir,5},{p_deFreq,7500},{p_deThresh,-28},{p_deRatio,3},{p_stWidth,135},{p_revDecay,2.8f},{p_revMix,28},{p_dlyMix,15}} },
     { "VOCAL - STUDIO CLEAN", "VOCAL", {{p_tuneOn,0},{p_compRatio,2},{p_compMakeup,2},{p_stWidth,100},{p_revType,1},{p_revDecay,0.8f},{p_revMix,8},{p_dlyOn,0}} },
     { "TRAP - DARK VOCAL", "TRAP", {{p_tuneRetune,3},{p_tuneHumanize,5},{p_compRatio,5},{p_compThresh,-22},{p_compMakeup,4},{p_eqHigh,-3},{p_eqAir,-4},{p_eqLow,2},{p_revDecay,3.2f},{p_revMix,24},{p_dlyDiv,5},{p_dlyMix,22},{p_dlyFeedback,48}} },
     { "VOCAL - PRESENCE", "VOCAL|POP", {{p_eqLowMid,-3},{p_eqHighMid,4},{p_eqHigh,2},{p_compRatio,3.5f},{p_deThresh,-29},{p_revMix,15}} },
     { "VOCAL - WARM", "VOCAL|R&B", {{p_eqLowCut,60},{p_eqLow,2.5f},{p_eqLowMid,1},{p_eqHighMid,-1.5f},{p_eqAir,-1},{p_compAttack,30},{p_compRelease,220},{p_revType,2},{p_revMix,18}} },
     { "VOCAL - NATURAL", "VOCAL", {{p_tuneRetune,60},{p_tuneHumanize,80},{p_tuneAmount,60},{p_compRatio,2},{p_compMakeup,1.5f},{p_gateRange,-15},{p_stWidth,100},{p_revType,1},{p_revMix,12},{p_dlyOn,0}} },
    };
    return list;
}
}
