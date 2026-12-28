#pragma once
// Tabla única de parámetros: la usan el DSP, JUCE, los presets y las pruebas.
// X(id, nombre, mín, máx, defecto, centro(0=lineal), tipo, opciones, unidad)
#define MT_PARAMS(X) \
 X(bypass,"Bypass",0,1,0,0,Toggle,"","") \
 X(gateOn,"Gate On",0,1,1,0,Toggle,"","") \
 X(gateThresh,"Gate Threshold",-80,0,-45,0,Float,"","dB") \
 X(gateRange,"Gate Range",-80,0,-30,0,Float,"","dB") \
 X(gateAttack,"Gate Attack",0.1f,50,2,5,Float,"","ms") \
 X(gateRelease,"Gate Release",10,1000,150,150,Float,"","ms") \
 X(tuneOn,"AutoTune On",0,1,1,0,Toggle,"","") \
 X(tuneRetune,"Retune Speed",0,100,25,0,Float,"","") \
 X(tuneHumanize,"Humanize",0,100,35,0,Float,"","") \
 X(tuneAmount,"Correction",0,100,100,0,Float,"","%") \
 X(tuneKey,"Key",0,11,4,0,Choice,"C|C#|D|D#|E|F|F#|G|G#|A|A#|B","") \
 X(tuneScale,"Scale",0,2,1,0,Choice,"Major|Minor|Chromatic","") \
 X(compOn,"Comp On",0,1,1,0,Toggle,"","") \
 X(compThresh,"Comp Threshold",-60,0,-18,0,Float,"","dB") \
 X(compRatio,"Comp Ratio",1,20,3,4,Float,"",":1") \
 X(compAttack,"Comp Attack",0.1f,100,15,15,Float,"","ms") \
 X(compRelease,"Comp Release",10,1000,120,150,Float,"","ms") \
 X(compMakeup,"Makeup",0,24,2.5f,0,Float,"","dB") \
 X(compMix,"Comp Mix",0,100,100,0,Float,"","%") \
 X(eqOn,"EQ On",0,1,1,0,Toggle,"","") \
 X(eqLowCut,"Low Cut",20,400,70,90,Float,"","Hz") \
 X(eqLow,"Low",-18,18,0,0,Float,"","dB") \
 X(eqLowMid,"Low Mid",-18,18,0,0,Float,"","dB") \
 X(eqHighMid,"High Mid",-18,18,0,0,Float,"","dB") \
 X(eqHigh,"High",-18,18,0,0,Float,"","dB") \
 X(eqAir,"Air",-18,18,0,0,Float,"","dB") \
 X(eqLowF,"Low Freq",40,300,120,120,Float,"","Hz") \
 X(eqLowMidF,"Low Mid Freq",150,1500,450,450,Float,"","Hz") \
 X(eqHighMidF,"High Mid Freq",1000,6000,2800,2800,Float,"","Hz") \
 X(eqHighF,"High Freq",3000,12000,7000,7000,Float,"","Hz") \
 X(eqAirF,"Air Freq",9000,18000,13000,0,Float,"","Hz") \
 X(deOn,"DeEsser On",0,1,1,0,Toggle,"","") \
 X(deFreq,"DeEss Frequency",2000,12000,6000,6000,Float,"","Hz") \
 X(deThresh,"DeEss Threshold",-60,0,-25,0,Float,"","dB") \
 X(deRatio,"DeEss Ratio",1,10,2,0,Float,"",":1") \
 X(deAmount,"DeEss Intensity",0,100,100,0,Float,"","%") \
 X(stOn,"Stereo On",0,1,1,0,Toggle,"","") \
 X(stWidth,"Width",0,200,120,0,Float,"","%") \
 X(stBalance,"Balance",-100,100,0,0,Float,"","") \
 X(stMS,"M/S Mode",0,1,0,0,Toggle,"","") \
 X(stMono,"Mono Check",0,1,0,0,Toggle,"","") \
 X(revOn,"Reverb On",0,1,1,0,Toggle,"","") \
 X(revType,"Reverb Type",0,2,0,0,Choice,"HALL|ROOM|PLATE","") \
 X(revPre,"Pre-Delay",0,200,20,0,Float,"","ms") \
 X(revDecay,"Decay",0.2f,10,1.8f,2,Float,"","s") \
 X(revMix,"Reverb Mix",0,100,25,0,Float,"","%") \
 X(dlyOn,"Delay On",0,1,1,0,Toggle,"","") \
 X(dlyMode,"Delay Mode",0,1,0,0,Choice,"PING PONG|STEREO","") \
 X(dlySync,"Delay Sync",0,1,1,0,Toggle,"","") \
 X(dlyDiv,"Delay Division",0,7,3,0,Choice,"1/16|1/8|1/8 D|1/4|1/4 T|1/4 D|1/2|1/1","") \
 X(dlyTime,"Delay Time",20,2000,375,350,Float,"","ms") \
 X(dlyFeedback,"Feedback",0,95,35,0,Float,"","%") \
 X(dlyMix,"Delay Mix",0,100,20,0,Float,"","%") \
 X(outOn,"Output On",0,1,1,0,Toggle,"","") \
 X(outGain,"Output Gain",-24,24,0,0,Float,"","dB") \
 X(limiterOn,"Limiter",0,1,1,0,Toggle,"","")

namespace mt {
enum PID {
#define X(id,...) p_##id,
    MT_PARAMS(X)
#undef X
    numParams
};
enum class Kind { Float, Toggle, Choice };
struct ParamInfo { const char* id; const char* name; float min, max, def, centre; Kind kind; const char* choices; const char* unit; };
inline const ParamInfo paramInfo[numParams] = {
#define X(id,name,mn,mx,df,c,k,ch,u) { #id, name, float(mn), float(mx), float(df), float(c), Kind::k, ch, u },
    MT_PARAMS(X)
#undef X
};
}
