// 192 extra original sounds designed around 49 timbres. Four related but
// distinct recipes per timbre (bank variant, shape, tuning and modulation).
// Existing slots 1-128 are never renumbered, including old user presets.
static void appendFactoryPresets(std::vector<Preset>& presets) {
 struct Voice {
  const char* name;
  int family1,family2,join,ratio;
  float pitch,shape1,shape2,fm,fold;
  int tilt,echo,chord,detune,drive,decay;
  bool sync;
 };
 static const Voice voices[7][7]={
  { // Bass — sub, pulse, acid, FM, saturated, reed, fifths
   {"SubCore",29,0,CB_ADD,5,-2,.12f,.03f,0,.03f,0,0,-1,0,15,0,false},
   {"PulseB",3,29,CB_ADD,5,-2,.25f,.18f,.015f,.07f,8,0,-1,0,20,0,false},
   {"AcidB",23,5,CB_OSC1,10,-1,.30f,.45f,.045f,.18f,24,0,-1,0,30,0,true},
   {"FMBass",4,0,CB_OSC1,11,-2,.14f,.02f,.10f,.05f,0,0,-1,0,18,0,false},
   {"GrindB",6,26,CB_FOLD,5,-2,.40f,.35f,.036f,.27f,20,0,-1,0,36,0,false},
   {"ReedB",22,0,CB_ADD,8,-2,.18f,.05f,.012f,0,0,4,-1,0,20,0,false},
   {"FifthB",18,29,CB_ADD,10,-2,.28f,.11f,.015f,.05f,5,0,-1,0,25,0,false}
  },
  { // Lead — expressive pitched timbres
   {"SyncLd",5,0,CB_OSC1,12,0,.30f,.12f,.023f,.12f,19,0,-1,0,20,0,true},
   {"BrassLd",21,3,CB_ADD,8,0,.28f,.22f,.01f,.06f,4,0,-1,0,18,0,false},
   {"GlassLd",19,4,CB_RING,11,0,.16f,.14f,.055f,.05f,0,9,-1,0,12,0,false},
   {"ChipLd",9,8,CB_XOR,10,0,.29f,.22f,.007f,0,0,0,-1,0,15,0,false},
   {"VoxLd",15,2,CB_OSC1,9,0,.26f,.37f,.03f,0,7,9,-1,0,20,0,false},
   {"FoldLd",6,18,CB_FOLD,8,0,.23f,.25f,.018f,.25f,14,0,-1,0,30,0,false},
   {"PluckLd",27,19,CB_ADD,11,0,.22f,.1f,.016f,.03f,0,22,-1,0,12,0,false}
  },
  { // Pad — chord voicings and gentle blending
   {"SilkPd",16,1,CB_ADD,8,-1,.16f,.15f,.008f,0,0,28,25,22,18,0,false},
   {"ChoirPd",20,15,CB_MORPH,8,-1,.20f,.30f,.005f,0,0,35,33,26,15,0,false},
   {"AirPad",19,16,CB_ADD,8,0,.12f,.18f,.008f,0,0,38,53,34,14,0,false},
   {"WarmPd",18,10,CB_ADD,8,-1,.25f,.14f,.01f,0,3,28,18,36,20,0,false},
   {"OrganPd",28,16,CB_ADD,8,-1,.24f,.27f,.005f,0,0,20,24,18,15,0,false},
   {"HaloPd",25,20,CB_MORPH,8,-1,.20f,.32f,.009f,0,0,50,62,20,17,0,false},
   {"SusPad",1,22,CB_ADD,8,-1,.33f,.2f,.006f,0,2,33,21,24,18,0,false}
  },
  { // Ambient — echo, wide spacing and evolving spectra
   {"MoonAmb",24,16,CB_ADD,8,-1,.14f,.18f,.012f,0,0,70,62,20,15,0,false},
   {"MistAmb",25,19,CB_MORPH,8,0,.12f,.18f,.008f,0,0,78,53,23,12,0,false},
   {"DeepFog",24,29,CB_MIN,5,-2,.24f,.1f,.008f,0,0,63,-1,0,15,0,false},
   {"StarAmb",19,1,CB_RING,10,0,.19f,.12f,.025f,0,0,66,55,24,17,0,false},
   {"TideAmb",14,24,CB_PHASE,8,-1,.28f,.15f,.027f,0,8,68,61,24,18,0,false},
   {"CloudA",20,16,CB_ADD,8,-1,.19f,.23f,.005f,0,0,66,72,30,12,0,false},
   {"DawnAmb",27,25,CB_ADD,9,0,.20f,.10f,.012f,0,0,56,-1,0,14,0,false}
  },
  { // Percussion — SYNC input triggers the envelope.
   {"RoundK",0,29,CB_ADD,5,-3,.03f,.05f,.008f,0,0,0,-1,0,12,61,false},
   {"FMPerc",0,4,CB_OSC1,13,-1,.05f,.28f,.17f,.08f,0,0,-1,0,20,54,false},
   {"WoodHit",27,1,CB_RING,10,0,.22f,.10f,.039f,0,0,3,-1,0,12,49,false},
   {"MetalHit",11,4,CB_RING,15,0,.22f,.32f,.08f,.1f,0,10,-1,0,18,63,false},
   {"NoiseHit",13,9,CB_ADD,12,0,.48f,.31f,.035f,.09f,0,0,-1,0,15,28,false},
   {"TomHit",0,12,CB_ADD,9,-2,.12f,.25f,.025f,0,0,6,-1,0,15,60,false},
   {"BellHit",19,11,CB_RING,13,0,.18f,.17f,.06f,0,0,20,-1,0,10,69,false}
  },
  { // FX — resonators, glitch, fold and modulated tones.
   {"EchoFX",12,5,CB_MIN,6,-1,.34f,.27f,.04f,0,15,83,-1,0,20,0,false},
   {"CrushFX",8,26,CB_XOR,11,0,.36f,.42f,.017f,.16f,10,25,-1,0,18,0,false},
   {"SweepFX",14,17,CB_PHASE,8,0,.25f,.52f,.06f,.14f,10,45,-1,0,18,0,false},
   {"DroneFX",24,13,CB_MORPH,5,-2,.33f,.30f,.025f,0,0,76,-1,0,20,0,false},
   {"RingFX",11,7,CB_RING,14,0,.23f,.33f,.04f,.05f,0,37,-1,0,14,0,false},
   {"FoldFX",6,30,CB_FOLD,10,-1,.45f,.38f,.06f,.47f,22,30,-1,0,26,0,false},
   {"PulseFX",3,9,CB_AND,12,0,.20f,.42f,.02f,.1f,3,19,-1,0,15,0,false}
  },
  { // Experimental — original digital algebra and spectral combinations.
   {"Fractal",31,7,CB_GLCH,9,-1,.42f,.32f,.026f,.20f,13,16,-1,0,21,0,false},
   {"BitMaze",8,26,CB_NAND,10,0,.41f,.28f,.017f,.06f,6,12,-1,0,15,0,false},
   {"PhaseNet",14,30,CB_PHASE,11,-1,.35f,.44f,.13f,.06f,16,22,-1,0,25,0,false},
   {"CrossWev",30,3,CB_INLV,9,0,.30f,.33f,.02f,.1f,5,10,-1,0,18,0,false},
   {"NegSpace",25,12,CB_SUB,10,-1,.37f,.29f,.02f,.08f,0,43,-1,0,16,0,false},
   {"OrMesh",26,9,CB_OR,11,0,.28f,.42f,.03f,.10f,7,15,-1,0,18,0,false},
   {"MaxFlux",7,31,CB_MAX,8,-1,.53f,.39f,.033f,.13f,16,20,-1,0,20,0,false}
  }
 };
 int slot=LEGACY_PRESETS;
 const float shapeDelta[4]={-.08f,.04f,.18f,.31f};
 const float fmScale[4]={.65f,1.f,1.30f,1.60f};
 // Each variant uses different source waves/ratios and a separate tuning.
 for(int category=1;category<=7;category++){
  for(int recipe=0;recipe<7;recipe++)for(int variant=0;variant<4;variant++){
   if(category>=4 && recipe==6 && variant==3)continue;
   const Voice& v=voices[category-1][recipe];Preset p;
   p.category=category;
   // At most eight ASCII characters including variant number.
   std::snprintf(p.name,9,"%.7s%d",v.name,variant+1);
   p.s.bank[0]=v.family1*4+variant;p.s.bank[1]=v.family2*4+(variant+recipe+1)%4;
   p.s.combo=v.join;p.s.quant=true;p.s.intSync=v.sync;p.s.sync=v.sync?SY_HARD:SY_OFF;
   p.knob[0]=v.pitch;p.knob[1]=0;
   p.knob[2]=clamp(v.fm*fmScale[variant],0.f,1.f);
   int ratio=v.ratio;
   if(category==1||category==2||category>=5)ratio=clamp(ratio+(variant==2?1:variant==3?-1:0),0,15);
   p.knob[3]=ratio/15.f;p.knob[4]=clamp(v.shape1+shapeDelta[variant],0.f,1.f);p.knob[5]=clamp(v.shape2+shapeDelta[(variant+1)%4],0.f,1.f);
   p.knob[6]=clamp(v.fold+(variant==3?.12f:variant==2?.04f:0.f),0.f,1.f);
   p.s.tilt=clamp(v.tilt+variant*3,0,99);p.s.echo=clamp(v.echo+variant*3,0,99);
   p.s.chord=v.chord>=0;p.s.chordType=p.s.chord?clamp(v.chord+(variant==2?1:0),0,95):18;
   p.s.detune=clamp(v.detune+variant*5,0,99);p.s.drive=clamp(v.drive+variant*3,0,99);
   p.s.perc=category==5;p.s.decay=p.s.perc?clamp(v.decay+variant*4,0,99):60;
   if(category==3||category==4){p.s.tiltB=true;p.s.echoB=true;}
   if(category==6||category==7){p.s.tiltB=true;p.s.comboB=variant==3;p.s.echoB=true;}
   if(category==6&&recipe==2)p.s.lfo=LFO_OSC2;
   if(category==5){p.s.sync=SY_HARD;p.s.decayB=true;}
   presets[slot++]=p;
  }
 }
}
