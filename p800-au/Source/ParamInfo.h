#pragma once
struct ParamInfo { int id; const char* group; const char* name; int max; const char* labels; };
// labels: '|' separated value names, or nullptr for plain numbers
static const ParamInfo kParamInfo[] = {
 {11,"DCO 1","Octave",2,"16'|8'|4'"},{12,"DCO 1","Waveform",1,"Saw|Square"},{13,"DCO 1","16'",1,"Off|On"},{14,"DCO 1","8'",1,"Off|On"},
 {15,"DCO 1","4'",1,"Off|On"},{16,"DCO 1","2'",1,"Off|On"},{17,"DCO 1","Level",31,nullptr},{18,"DCO 1","Double",1,"Off|On"},
 {21,"DCO 2","Octave",2,"16'|8'|4'"},{22,"DCO 2","Waveform",1,"Saw|Square"},{23,"DCO 2","16'",1,"Off|On"},{24,"DCO 2","8'",1,"Off|On"},
 {25,"DCO 2","4'",1,"Off|On"},{26,"DCO 2","2'",1,"Off|On"},{27,"DCO 2","Level",31,nullptr},{28,"DCO 2","Interval",4,"Unison|Min 3rd|Maj 3rd|4th|5th"},
 {31,"DCO 2","Detune",7,nullptr},{32,"Noise","Level",15,nullptr},{33,"VCF","Cutoff",99,nullptr},{34,"VCF","Resonance",15,nullptr},
 {35,"VCF","Kbd track",2,"0|1/2|1"},{36,"VCF","EG polarity",1,"Normal|Invert"},{37,"VCF","EG intensity",15,nullptr},{38,"VCF","EG trigger",1,"Single|Multi"},
 {41,"DEG 1","Attack",31,nullptr},{42,"DEG 1","Decay",31,nullptr},{43,"DEG 1","Break pt",31,nullptr},{44,"DEG 1","Slope",31,nullptr},{45,"DEG 1","Sustain",31,nullptr},{46,"DEG 1","Release",31,nullptr},
 {51,"DEG 2","Attack",31,nullptr},{52,"DEG 2","Decay",31,nullptr},{53,"DEG 2","Break pt",31,nullptr},{54,"DEG 2","Slope",31,nullptr},{55,"DEG 2","Sustain",31,nullptr},{56,"DEG 2","Release",31,nullptr},
 {61,"DEG 3","Attack",31,nullptr},{62,"DEG 3","Decay",31,nullptr},{63,"DEG 3","Break pt",31,nullptr},{64,"DEG 3","Slope",31,nullptr},{65,"DEG 3","Sustain",31,nullptr},{66,"DEG 3","Release",31,nullptr},
 {71,"MG","Frequency",15,nullptr},{72,"MG","Delay",15,nullptr},{73,"MG","DCO",15,nullptr},{74,"MG","VCF",15,nullptr},{75,"Bend","DCO",12,nullptr},{76,"Bend","VCF",1,"Off|On"},{77,"Chorus","On/Off",1,"Off|On"}};
static const int kNumParamInfo = sizeof(kParamInfo)/sizeof(kParamInfo[0]);
