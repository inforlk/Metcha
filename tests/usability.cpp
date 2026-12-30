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
 assert(lowerText("Gemina 2.0.2") == "gemina 2.0.2");
 // Only the momentary buttons may modify sound or focus through press().
 {
  const Settings original = m.set;
  const int originalFocus = m.focus;
  const M::ParamId continuous[] = {
   M::PITCH_PARAM, M::FINE_PARAM, M::SHAPE1_PARAM, M::SHAPE2_PARAM,
   M::FOLD_PARAM, M::FM2_TO_1_PARAM, M::RATIO_PARAM, M::MACRO_PARAM,
   M::SHAPE1_ATT_PARAM, M::SHAPE2_ATT_PARAM, M::FM2_TO_1_ATT_PARAM,
   M::FM_ATT_PARAM, M::FOLD_CV_ATT_PARAM, M::AUX_ATT_PARAM,
   M::RATIO_ATT_PARAM, M::MACRO_ATT_PARAM, M::PARAMS_LEN
  };
  for (auto id : continuous) {
   m.press(id);
   assert(sameSettings(original, m.set) && m.focus == originalFocus);
  }
 }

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
 puts("PASS previous 2.0.2 usability tests");fflush(stdout);
 // Preview saves exactly one original sound, not bank data or undo state.
 m.loadPreset(2);m.params[M::SHAPE1_PARAM].setValue(.37f);m.presetMode=true;m.morph=true;m.focus=M::P_SLOT;
 M::SoundState original; m.captureSound(original);auto recentBefore=m.recent;auto previousUndo=m.undoSound;
 assert(m.enqueue({M::Edit::Preview,3}));m.process(args);
 assert(m.previewing&&m.loadedSlot==2&&m.slot==3&&!m.morph&&m.recent==recentBefore);
 m.turn(2);assert(m.previewSlot==5);m.publishDisplay();m.readDisplay(shown);assert(shown.previewing);
 m.togglePresetMode();Preset restored;m.capture(restored);
 assert(!m.previewing&&m.presetMode&&m.morph&&m.slot==original.slot&&samePresetSound(restored,original.sound));
 assert(samePresetSound(m.undoSound.sound,previousUndo.sound)&&m.recent==recentBefore);
 m.previewPreset(4);m.press(M::CYCLE_PARAM);assert(!m.previewing&&m.loadedSlot==4&&m.recent[0]==4);
 m.undo();m.capture(restored);assert(samePresetSound(restored,original.sound));
 // Recent history is unique, newest first, bounded and manual-load only.
 for(int i=10;i<20;i++)m.loadPreset(i);
 m.loadPreset(15);assert(m.recent[0]==15&&m.recent[1]==19&&m.recent[7]==12);
 m.previewPreset(30);
 // The headless test has no Rack Engine; exercise the serialization hook
 // with the same parameter array layout as Module::toJson().
 auto* patchJson=json_object();json_object_set_new(patchJson,"data",m.dataToJson());
 auto* list=json_array();for(int k=0;k<NKNOB;k++){
  int id=M::presetParam(k);
  json_array_append_new(list,json_pack("{s:i,s:f}","id",id,"value",double(m.params[id].getValue())));
 }
 json_object_set_new(patchJson,"params",list);m.serializePreviewOriginal(patchJson);
 assert(json_integer_value(json_object_get(json_object_get(patchJson,"data"),"loadedSlot"))==15);
 auto* serializedParams=json_object_get(patchJson,"params");int checked=0;
 for(size_t n=0;n<json_array_size(serializedParams);n++){
  auto* entry=json_array_get(serializedParams,n);
  for(int k=0;k<NKNOB;k++)if(json_integer_value(json_object_get(entry,"id"))==M::presetParam(k)){
   assert(std::fabs(json_number_value(json_object_get(entry,"value"))-m.previewOriginal.sound.knob[k])<1e-6);checked++;
  }
 }
 assert(checked==NKNOB);json_decref(patchJson);assert(m.previewing&&m.loadedSlot==15);m.cancelPreview();
 puts("PASS preview, recent history and serialization");fflush(stdout);
 // Lock protects both panel SAVE and menu SAVE, bank import, and factory reset.
 m.loadPreset(70);auto protectedPreset=m.presets[70];
 assert(m.enqueue({M::Edit::LockPreset,70}));m.process(args);assert(m.presets[70].locked);
 m.params[M::SHAPE1_PARAM].setValue(.81f);m.presetMode=true;m.focus=M::P_SLOT;
 m.press(M::TABLE_PARAM);m.turn(1);m.press(M::TABLE_PARAM);
 assert(samePresetSound(m.presets[70],protectedPreset)&&m.presets[70].locked);
 assert(m.enqueue({M::Edit::Save,70}));m.process(args);assert(samePresetSound(m.presets[70],protectedPreset));
 M::Edit import(M::Edit::Import);import.bank=m.factory;import.bank[70].knob[4]=.94f;import.bank[71].knob[4]=.94f;
 assert(m.enqueue(std::move(import)));m.process(args);assert(samePresetSound(m.presets[70],protectedPreset)&&m.presets[71].knob[4]==.94f);
 assert(m.enqueue({M::Edit::Factory}));m.process(args);assert(m.presets[70].locked&&samePresetSound(m.presets[70],protectedPreset));
 puts("PASS lock protection");fflush(stdout);
 // Amount controls interpolation and locks (100% remains the default).
 assert(m.enqueue({M::Edit::RandomAmount,25}));m.process(args);
 m.randomLocks=0;m.params[M::SHAPE1_PARAM].setValue(0.f);m.smart();
 assert(m.params[M::SHAPE1_PARAM].getValue()<=.25f&&m.randomAmount==25);
 m.randomLocks=63;m.capture(before);m.smart();m.capture(restored);assert(samePresetSound(before,restored));
 // Tooltips affect descriptions only, not the native label/value or switch settings.
 assert(m.controlTooltips.load());
 for(int id=0;id<M::PARAMS_LEN;id++)assert(!m.getParamQuantity(id)->getDescription().empty());
 auto* shape=m.getParamQuantity(M::SHAPE1_PARAM);
 const auto shapeLabel=shape->getLabel();
 const auto shapeDescription=shape->getDescription();
 m.controlTooltips=false;
 for(int id=0;id<M::PARAMS_LEN;id++)assert(m.getParamQuantity(id)->getDescription().empty());
 assert(shape->getLabel()==shapeLabel&&shape->description==shapeDescription);

 auto history=m.recent;
 m.panelTheme=2;m.randomLocks=19;m.presets[100].category=5;m.presets[100].favorite=true;
 auto* j=m.dataToJson();M copy;copy.dataFromJson(j);
 assert(!copy.showStartupIntro(0.));
 assert(!copy.controlTooltips.load()&&copy.getParamQuantity(M::SHAPE1_PARAM)->getDescription().empty());
 copy.loadPreset(2);copy.panelTheme=0;assert(!copy.showStartupIntro(0.));copy.panelTheme=2;
 assert(copy.presets[70].locked&&copy.randomAmount==25&&copy.recent[0]==2&&history[0]==70);
 assert(copy.panelTheme==2&&copy.randomLocks==19&&copy.presets[100].category==5&&copy.presets[100].favorite);
 // Legacy appearance and routing migrate; repeated presses always focus only.
 json_object_del(j,"theme");json_object_del(j,"themeSchema");json_object_del(j,"easy");json_object_del(j,"randomLocks");json_object_set_new(j,"light",json_integer(1));
 auto* presets=json_object_get(j,"presets");while(json_array_size(presets)>LEGACY_PRESETS)json_array_remove(presets,json_array_size(presets)-1);
 for(int i=0;i<LEGACY_PRESETS;i++)json_object_del(json_array_get(presets,i),"category");
 json_object_del(j,"controlTooltips");
 M legacy;legacy.controlTooltips=false;legacy.dataFromJson(j);assert(legacy.controlTooltips.load()&&!legacy.getParamQuantity(M::TABLE_PARAM)->getDescription().empty());assert(legacy.panelTheme==1&&legacy.randomLocks==M::LOCK_PITCH);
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
 // Echo options survive preset, patch, Undo/Redo and A/B paths.
 {
  Settings old;auto* data=m.settingsToJson(old);
  assert(!json_object_get(data,"echoMode")&&!json_object_get(data,"echoTiming")&&!json_object_get(data,"echoFeedback"));
  Settings changed;changed.echoMode=ECHO_AMBIENT;changed.echoTiming=ECHO_CLOCK_TWO;changed.echoFeedback=85;
  m.settingsFromJson(data,changed);assert(sameSettings(old,changed));json_decref(data);
  m.set=old;
  assert(m.enqueue(M::Edit(M::Edit::EchoModeChoice,ECHO_CLEAN)));
  assert(m.enqueue(M::Edit(M::Edit::EchoTimingChoice,ECHO_CLOCK_HALF)));
  assert(m.enqueue(M::Edit(M::Edit::EchoFeedbackChoice,75)));
  m.flushEdits();
  assert(m.set.echoMode==ECHO_CLEAN&&m.set.echoTiming==ECHO_CLOCK_HALF&&m.set.echoFeedback==75);
  m.undo();assert(m.set.echoFeedback==50);m.redo();assert(m.set.echoFeedback==75);
  assert(!sameSettings(old,m.set));
  auto* modern=m.settingsToJson(m.set);Settings copy;m.settingsFromJson(modern,copy);
  assert(sameSettings(m.set,copy));json_decref(modern);
  Preset sound;m.capture(sound);m.presets[64]=sound;m.set=old;m.apply(m.presets[64]);
  assert(sameSettings(m.set,copy));
  m.startAB();m.switchAB();m.set.echoMode=ECHO_AMBIENT;m.switchAB();assert(m.set.echoMode==ECHO_CLEAN);
  m.switchAB();assert(m.set.echoMode==ECHO_AMBIENT);
  m.set=copy;m.smart();assert(m.set.echoMode==copy.echoMode&&m.set.echoTiming==copy.echoTiming&&m.set.echoFeedback==copy.echoFeedback);
  auto* patch=m.dataToJson();m.set=old;m.dataFromJson(patch);json_decref(patch);
  assert(m.set.echoMode==copy.echoMode&&m.set.echoTiming==copy.echoTiming&&m.set.echoFeedback==copy.echoFeedback);
 }
 // New FX settings roundtrip; a pre-2.0.4 preset restores defaults.
 {
  Settings old, fx;
  fx.echoMode=FX_SHIMMER;fx.echo=55;fx.reverbSize=99;fx.reverbDecay=75;fx.reverbDamping=25;fx.reverbPredelay=120;
  auto* json=m.settingsToJson(fx);
  Settings copy;m.settingsFromJson(json,copy);json_decref(json);
  assert(sameSettings(fx,copy));
  json=m.settingsToJson(old);m.settingsFromJson(json,copy);json_decref(json);
  assert(copy.echoMode==ECHO_CLASSIC&&copy.reverbSize==50&&copy.reverbDecay==50&&copy.reverbDamping==50&&copy.reverbPredelay==20);
  auto original=m.presets[64];
  assert(m.enqueue(M::Edit(M::Edit::FxFactorySound,10)));
  m.flushEdits();
  assert(m.set.echoMode==FX_SHIMMER&&samePresetSound(original,m.presets[64]));
 }
 // Verify the exact menu that both entry points call, including submenu contents.
 mockPlugin.version="2.0.4";pluginInstance=&mockPlugin;
 ui::Menu menu;MetchaGeminaWidget::quick(&menu,&m);
 auto* heading=dynamic_cast<ui::MenuLabel*>(menu.children.front());assert(heading && heading->text=="Gemina 2.0.4");pluginInstance=nullptr;
 std::vector<std::string> labels;
 const std::string expected[]={"1 - OSC 1 Wavetable","2 - OSC 2 Wavetable","3 - JOIN mode","4 - Chord type","5 - MACRO destinations","6 - Presets","7 - Sound tools","8 - Panel Theme","9 - Display","10 - Audio quality","11 - WAV import / export","12 - FX","13 - Quick guide..."};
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
   std::unique_ptr<ui::Menu> sub(item->createChildMenu());
   auto items=[](ui::Menu* menu){
    std::vector<ui::MenuItem*> result;
    for(auto* row:menu->children)if(auto* action=dynamic_cast<ui::MenuItem*>(row))result.push_back(action);
    return result;
   };
   auto entries=items(sub.get());
   const std::string expectedPresets[]={"1 - Browse / Search","2 - Categories","3 - Favorites","4 - Recent presets","5 - Preview presets","6 - Random preset","7 - Manage presets","8 - Initialize sound (INIT)"};
   assert(entries.size()==8);
   for(int i=0;i<8;i++)assert(entries[i]->text==expectedPresets[i]);
   std::unique_ptr<ui::Menu> browse(entries[0]->createChildMenu());
   auto browsers=items(browse.get());
   const std::string expectedBrowsers[]={"All presets","Factory presets","FX factory sounds","User presets"};
   assert(browsers.size()==4);
   for(int i=0;i<4;i++)assert(browsers[i]->text==expectedBrowsers[i]);
   std::unique_ptr<ui::Menu> fx(browsers[2]->createChildMenu());
   assert(items(fx.get()).size()==12);
   std::unique_ptr<ui::Menu> categories(entries[1]->createChildMenu());
   auto categoryItems=items(categories.get());
   const int categoryOrder[]={4,1,7,6,2,3,5,0};
   assert(categoryItems.size()==8);
   for(int i=0;i<8;i++)assert(categoryItems[i]->text==CATEGORIES[categoryOrder[i]]);
   std::unique_ptr<ui::Menu> favorites(entries[2]->createChildMenu());
   auto* search=dynamic_cast<MetchaGeminaWidget::SearchBox*>(favorites->children.front());
   assert(search&&search->favorites);
   std::unique_ptr<ui::Menu> manage(entries[6]->createChildMenu());
   auto actions=items(manage.get());
   assert(actions.size()==8&&actions.back()->text=="Reset presets to factory...");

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
   assert(count==6);
   auto* toggle=dynamic_cast<ui::MenuItem*>(sub->children.back());assert(toggle&&toggle->text=="Control tooltips");
   // Invoke the actual menu callback without a window or event dispatch.
   event::Action action;toggle->onAction(action);assert(m.controlTooltips.load());
   assert(m.getParamQuantity(M::SHAPE1_PARAM)->getDescription()==shapeDescription);
   toggle->onAction(action);assert(!m.controlTooltips.load());
  }
 }
 assert(labels.size()==13);for(int i=0;i<13;i++)assert(labels[i]==expected[i]);
 printf("PASS 2.0.3: startup intro insert-only, ordered I/O IDs, Easy-only migration, live LCD colors, 13 ordered menu items, preset preview/recents/locks, optional control tooltips, random amount, preset search/categories/random, INIT, dirty tracking, Undo/Redo, A/B, random locks, 2.3 patch migration and 2.4 JSON roundtrip\n");
}
