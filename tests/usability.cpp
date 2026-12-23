#include "../src/MetchaGemina.cpp"
#include <cassert>
Plugin* pluginInstance=nullptr;
int main() {
 // Menu widget destruction needs a Rack event context, even without a window.
 Context context;context.event=new widget::EventState;contextSet(&context);
 using M=MetchaGemina;
 M m;
 static_assert(M::PARAMS_LEN==29&&M::INPUTS_LEN==12&&M::OUTPUTS_LEN==4,"Keep control counts");
 static_assert(M::TABLE_PARAM==0 && M::PITCH_PARAM==8 && M::MACRO_PARAM==15 && M::CHORD_PARAM==16 && M::SHAPE1_ATT_PARAM==21 && M::MACRO_ATT_PARAM==28,"Parameters follow the panel");
 static_assert(M::VOCT1_INPUT==0 && M::FM2_TO_1_INPUT==4 && M::VOCT2_INPUT==5 && M::AUX_INPUT==9 && M::RATIO_INPUT==10 && M::MACRO_INPUT==11,"Inputs follow the panel");
 static_assert(M::MAIN_OUTPUT==0 && M::FOLD_OUTPUT==3 && M::PRESET_LIGHT==0 && M::PULSE_LIGHT==8,"Outputs and indicators follow the panel");
 // Nonuniform values catch incorrect preset-slot mappings after renumbering.
 Preset ordered; const float values[NKNOB]={1.25f,-.5f,.12f,.64f,.35f,.48f,.29f,-.61f};
 for(int i=0;i<NKNOB;i++)ordered.knob[i]=values[i];
 m.apply(ordered);Preset roundtrip;m.capture(roundtrip);
 for(int i=0;i<NKNOB;i++)assert(roundtrip.knob[i]==values[i]);
 assert(m.params[M::PITCH_PARAM].getValue()==values[0] && m.params[M::FM2_TO_1_PARAM].getValue()==values[2]);
 assert(m.params[M::RATIO_PARAM].getValue()==values[3] && m.params[M::SHAPE1_PARAM].getValue()==values[4]);
 assert(m.params[M::SHAPE2_PARAM].getValue()==values[5] && m.params[M::FOLD_PARAM].getValue()==values[6] && m.params[M::MACRO_PARAM].getValue()==values[7]);
 m.apply(m.factory[0]);
 assert(m.panelTheme==0);
 assert(m.showStartupIntro(0.) && m.showStartupIntro(2.59) && !m.showStartupIntro(2.6));
 m.intro=0;assert(!m.showStartupIntro(0.));m.intro=1;
 Plugin mockPlugin;mockPlugin.slug="Metcha";mockPlugin.addModel(modelMetchaGemina);plugin::plugins.push_back(&mockPlugin);
 M restoredNoData;restoredNoData.model=modelMetchaGemina;auto* bare=json_pack("{s:s,s:s}","plugin","Metcha","model","Gemina");restoredNoData.fromJson(bare);json_decref(bare);assert(!restoredNoData.showStartupIntro(0.));plugin::plugins.pop_back();
 assert(THEME_COUNT==3&&readTheme(0,0)==0&&readTheme(1,0)==0&&readTheme(2,0)==1&&readTheme(3,0)==2);
 for(int i=0;i<THEME_COUNT;i++)assert(readTheme(i,THEME_SCHEMA)==i);
 for(int i=0;i<PRESET_SLOTS;i++)assert(m.presets[i].category>=0&&m.presets[i].category<8);
 assert(matchesSearch("027 GlassFM Lead","gLaSs")&&!matchesSearch("Init","glass"));
 m.focus=M::F_COMBO;m.set.comboB=false;m.press(M::JOIN_PARAM);m.press(M::JOIN_PARAM);assert(!m.set.comboB);
 M::ProcessArgs args{};args.sampleRate=48000.f;args.sampleTime=1.f/48000.f;
 assert(m.enqueue(M::Edit(M::Edit::MacroRoute,0)));m.process(args);assert(m.set.comboB);
 m.press(M::JOIN_PARAM);m.press(M::JOIN_PARAM);assert(m.set.comboB);m.set.comboB=false;
 m.params[M::PITCH_PARAM].setValue(1.5f);m.set.bank[0]=23;m.slot=12;
 m.loadPreset(3);assert(m.slot==3&&m.undoValid);m.undo();assert(m.slot==12&&m.set.bank[0]==23&&m.params[M::PITCH_PARAM].getValue()==1.5f);
 m.redo();assert(m.slot==3&&m.set.combo==m.presets[3].s.combo);
 m.set.combo=4;m.params[M::SHAPE1_PARAM].setValue(.2f);m.switchAB();
 assert(m.abActive==1);m.set.combo=12;m.params[M::SHAPE1_PARAM].setValue(.9f);m.switchAB();
 assert(m.abActive==0&&m.set.combo==4&&m.params[M::SHAPE1_PARAM].getValue()==.2f);m.switchAB();
 assert(m.abActive==1&&m.set.combo==12&&m.params[M::SHAPE1_PARAM].getValue()==.9f);
 // Filtered random selection uses the displayed candidates and
 // avoids the currently loaded preset whenever there is an alternative.
 auto bass=matchingPresets(m.factory,"",1);
 assert(!bass.empty());for(int id:bass)assert(m.factory[id].category==1);
 auto factoryOnly=matchingPresets(m.factory,"",-1,false,1);
 assert(factoryOnly.size()==256);
 auto userOnly=matchingPresets(m.factory,"",-1,false,2);assert(userOnly.size()==128);
 auto favoriteCopy=m.factory;favoriteCopy[3].favorite=true;favoriteCopy[10].favorite=true;
 auto favorites=matchingPresets(favoriteCopy,"",-1,true);
 assert(favorites.size()==2&&randomPresetSlot(favorites,3,0)==10);
 assert(randomPresetSlot({3},3,0)==3&&randomPresetSlot({},3,0)==-1);
 auto search=matchingPresets(m.factory,"glassfm");assert(search.size()==1&&search[0]==1);
 // Merely browsing another slot must not mark the loaded preset as edited.
 m.loadPreset(3);assert(m.loadedSlot==3&&!m.presetModified());
 m.slot=4;assert(!m.presetModified());
 m.params[M::SHAPE2_PARAM].setValue(.13f);assert(m.presetModified());
 m.params[M::SHAPE2_PARAM].setValue(m.presets[3].knob[5]);assert(!m.presetModified());
 m.set.comboB=!m.set.comboB;assert(m.presetModified());m.set.comboB=!m.set.comboB;
 m.params[M::FM_ATT_PARAM].setValue(.42f);assert(!m.presetModified()); // trims aren't stored
 m.publishDisplay(); M::Display shown; m.readDisplay(shown);
 assert(shown.slot==4&&shown.loadedSlot==3&&!shown.presetEdited);
 auto savedBank=m.bankToJson(m.presets);
 assert(m.enqueue(M::Edit(M::Edit::Initialize)));m.process(args);
 assert(m.loadedSlot==-1&&m.presetModified()&&!m.presetMode&&!m.morph);
 Preset initialized;m.capture(initialized);assert(samePresetSound(initialized,Preset{}));
 assert(m.params[M::FM_ATT_PARAM].getValue()==.42f);
 auto untouched=m.bankToJson(m.presets);assert(json_equal(savedBank,untouched));json_decref(untouched);json_decref(savedBank);
 m.undo();assert(m.loadedSlot==3&&m.slot==4&&!m.presetModified());
 m.redo();assert(m.loadedSlot==-1&&m.presetModified());
 assert(m.enqueue(M::Edit(M::Edit::Save,70)));m.process(args);
 assert(m.loadedSlot==70&&!m.presetModified());
 {auto* state=m.dataToJson();std::unique_ptr<M> recovered(new M);recovered->apply(m.presets[70]);recovered->dataFromJson(state);json_decref(state);
 assert(recovered->loadedSlot==70&&!recovered->presetModified());}
 m.startAB();assert(m.abActive==0&&m.comparing()&&!m.abValid[1]);m.switchAB();
 m.params[M::SHAPE1_PARAM].setValue(.77f);m.publishDisplay();m.readDisplay(shown);
 assert(shown.comparing&&shown.compareMessage&&shown.abActive==1&&shown.abReady[0]&&shown.abReady[1]&&!shown.abEdited[0]&&shown.abEdited[1]);
 m.switchAB();assert(m.abActive==0&&!m.presetModified());m.switchAB();assert(m.abActive==1&&m.presetModified());
 m.startAB();assert(m.abActive==0&&!m.abValid[1]); // reset doesn't change the live sound
 m.randomLocks=63;Preset before; m.capture(before); m.smart();
 for(int i=0;i<8;i++)assert(m.params[M::presetParam(i)].getValue()==before.knob[i]);
 assert(m.set.bank[0]==before.s.bank[0]&&m.set.bank[1]==before.s.bank[1]&&m.set.combo==before.s.combo&&m.set.echo==before.s.echo);
 m.panelTheme=2;m.randomLocks=19;m.presets[100].category=5;m.presets[100].favorite=true;
 auto* j=m.dataToJson();M copy;copy.dataFromJson(j);
 assert(!copy.showStartupIntro(0.));
 copy.loadPreset(2);copy.panelTheme=0;assert(!copy.showStartupIntro(0.));copy.panelTheme=2;
 assert(copy.panelTheme==2&&copy.randomLocks==19&&copy.presets[100].category==5&&copy.presets[100].favorite);
 // Legacy appearance and routing migrate; repeated presses always focus only.
 json_object_del(j,"theme");json_object_del(j,"themeSchema");json_object_del(j,"easy");json_object_del(j,"randomLocks");json_object_set_new(j,"light",json_integer(1));
 auto* presets=json_object_get(j,"presets");while(json_array_size(presets)>LEGACY_PRESETS)json_array_remove(presets,json_array_size(presets)-1);
 for(int i=0;i<LEGACY_PRESETS;i++)json_object_del(json_array_get(presets,i),"category");
 M legacy;legacy.dataFromJson(j);assert(legacy.panelTheme==1&&legacy.randomLocks==M::LOCK_PITCH);
 assert(legacy.presets[3].category==factoryCategory(3)&&legacy.presets[100].category==0&&legacy.presets[100].favorite);
 assert(legacy.presets.size()==PRESET_SLOTS&&legacy.presets[128].category==1);
 json_object_set_new(j,"easy",json_integer(0));
 M formerAdvanced;formerAdvanced.dataFromJson(j);
 formerAdvanced.set.comboB=true;formerAdvanced.focus=M::F_COMBO;
 formerAdvanced.press(M::JOIN_PARAM);formerAdvanced.press(M::JOIN_PARAM);assert(formerAdvanced.set.comboB);
 auto migrated=formerAdvanced.dataToJson();assert(json_integer_value(json_object_get(migrated,"easy"))==1);json_decref(migrated);
 json_decref(j);
 // The actual LCD widget and menu waveform thumbnails share the live palette.
 FLcd lcd;lcd.module=&m;
 for(int t=0;t<THEME_COUNT;t++){m.panelTheme=t;auto a=lcd.accent();auto b=themeLcdColor(t);
  assert(fabs(a.r-b.r)<1e-6&&fabs(a.g-b.g)<1e-6&&fabs(a.b-b.b)<1e-6);
  assert(lcd.dimAccent().a==.18f&&lcd.secondary().r>=a.r);
 }
 // Verify the exact menu that both entry points call, including submenu contents.
 mockPlugin.version="2.0.2";pluginInstance=&mockPlugin;
 ui::Menu menu;MetchaGeminaWidget::quick(&menu,&m);
 auto* heading=dynamic_cast<ui::MenuLabel*>(menu.children.front());assert(heading && heading->text=="Gemina 2.0.2");pluginInstance=nullptr;
 std::vector<std::string> labels;
 const std::string expected[]={"1 - OSC 1 Wavetable","2 - OSC 2 Wavetable","3 - JOIN mode","4 - Chord type","5 - MACRO destinations","6 - Presets","7 - Sound tools","8 - Panel Theme","9 - Display","10 - Audio quality","11 - WAV import / export","12 - Quick guide..."};
 for(auto* child:menu.children)if(auto* item=dynamic_cast<ui::MenuItem*>(child)){
  labels.push_back(item->text);
  if(item->text=="8 - Panel Theme"){
   std::unique_ptr<ui::Menu> sub(item->createChildMenu());int count=0;
   for(auto* row:sub->children)if(auto* action=dynamic_cast<ui::MenuItem*>(row)){
    if(count<THEME_COUNT)assert(action->text==THEME_NAMES[count]);
    else assert(action->text=="Use this theme for new modules");
    count++;
   }
   assert(count==THEME_COUNT+1);
  }
  if(item->text=="6 - Presets"){
   std::unique_ptr<ui::Menu> sub(item->createChildMenu());bool randomFound=false,initFound=false;
   for(auto* row:sub->children)if(auto* action=dynamic_cast<ui::MenuItem*>(row)){
    randomFound|=action->text=="Random preset";initFound|=action->text=="Initialize sound (INIT)";
   }
   assert(randomFound&&initFound);
  }
  if(item->text=="7 - Sound tools"){
   std::unique_ptr<ui::Menu> sub(item->createChildMenu());bool found=false;
   for(auto* row:sub->children)if(auto* action=dynamic_cast<ui::MenuItem*>(row))found|=action->text=="Start new A/B comparison";
   assert(found);
  }
  if(item->text=="9 - Display"){
   std::unique_ptr<ui::Menu> sub(item->createChildMenu());int count=0;
   for(auto* row:sub->children)if(auto* action=dynamic_cast<ui::MenuItem*>(row)){
    assert(action->text.find("Advanced")==std::string::npos&&action->text.find("Easy")==std::string::npos);count++;
   }
   assert(count==5);
  }
 }
 assert(labels.size()==12);for(int i=0;i<12;i++)assert(labels[i]==expected[i]);
 printf("PASS 2.0.2: startup intro insert-only, ordered I/O IDs, Easy-only migration, live LCD colors, 12 ordered menu items, preset search/categories/random, INIT, dirty tracking, Undo/Redo, A/B, random locks, 2.3 patch migration and 2.4 JSON roundtrip\n");
}
