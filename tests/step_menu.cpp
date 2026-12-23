// Simula el lector de la interfaz a la vez que el motor procesa SYNC/TRIG.
#include "../src/MetchaGemina.cpp"
#include <cassert>
#include <chrono>
#include <thread>
#include <atomic>
#include <cstring>
#include <cstdio>
Plugin* pluginInstance = nullptr;
using M = MetchaGemina;
using E = M::Edit;
using Args = M::ProcessArgs;
static void init(M& m, int channels, int quality) {
	m.presetMode = true;
	m.stepMode = M::ST_FWD;
	m.stepBegin = m.slot = 0;
	m.stepEnd = 4;
	m.quality = quality;
	for (auto& o : m.outputs) o.channels = 1;
	auto& in = m.inputs[M::VOCT1_INPUT];
	in.channels = channels;
	for (int c = 0; c < channels; ++c) in.setVoltage(c / 12.f, c);
	m.inputs[M::SYNC_TRIG_INPUT].channels = 1;
}
static void tick(M& m, Args args, bool high) {
	m.inputs[M::SYNC_TRIG_INPUT].setVoltage(high ? 5.f : 0.f);
	m.process(args);
}
static void checkSame(M& a, M& b, int n) {
	assert(a.displayCounter == b.displayCounter && a.slot == b.slot);
	for (int o = 0; o < 4; ++o) {
		assert(a.outputs[o].getChannels() == n && b.outputs[o].getChannels() == n);
		for (int j = 0; j < n; ++j) {
			float x = a.outputs[o].getVoltage(j), y = b.outputs[o].getVoltage(j);
			assert(std::isfinite(x) && std::memcmp(&x, &y, sizeof(float)) == 0);
		}
	}
}
static void pulse(int n, int q) {
	std::unique_ptr<M> subject(new M), control(new M);
	auto& m = *subject;
	init(m, n, q);
	init(*control, n, q);
	Args args{48000, 1.f / 48000, 0};
	auto both = [&](bool high) {
		tick(m, args, high);
		tick(*control, args, high);
		checkSame(m, *control, n);
		++args.frame;
	};
	for (int i = 0; i < 512; ++i) both(false);
	std::atomic<int> stage{0};
	std::thread reader([&] {
		M::MenuView::Read hold(m.menuView);
		stage.store(1);
		while (stage.load() == 1) std::this_thread::yield();
		assert(m.menuView.status.slot == 0);
	});
	while (stage.load() == 0) std::this_thread::yield();
	auto before = m.displayCounter;
	auto angle = m.voices[0].ph1[0];
	for (int i = 0; i < 48; ++i) {
		both(true);
		assert(m.slot == 1 && m.loadedSlot == 1);
	}
	assert(m.displayCounter - before == 48 && m.voices[0].ph1[0] != angle);
	stage.store(2);
	reader.join();
	both(false);
	assert(m.menuView.get().slot == 1);
	for (int i = 0; i < 48; ++i) both(true);
	assert(m.slot == 2 && m.menuView.get().slot == 2);
	printf("PASS STEP channels=%d quality=%d covered=48 processed=48 slot=1->2->3 different_output_bits=0\n", n, q);
}
static void edits() {
	M m;
	Args args{48000, 1.f / 48000, 0};
	for (auto& o : m.outputs) o.channels = 1;
	auto run = [&](E e) { bool ok=m.enqueue(std::move(e)); assert(ok); m.process(args); ++args.frame; };
	run({E::Join, 13}); assert(m.set.combo == 13 && m.menuView.get().undoValid);
	run({E::Undo}); assert(m.set.combo == 0 && m.menuView.get().redoValid);
	run({E::Redo}); assert(m.set.combo == 13);
	run({E::Compare}); run({E::Join, 6}); run({E::Compare}); assert(m.set.combo == 13);
	run({E::Chord, 55}); assert(m.set.chord && m.menuView.get().set.chordType == 55);
	run({E::Bank, 0, 7}); assert(m.set.bank[0] == 7);
	run({E::Save, 379}); assert(m.menuView.get().slot == 379);
	E rename(E::Rename,379); std::strcpy(rename.name, "My STEP"); run(std::move(rename));
	run({E::Favorite,379}); run({E::Category,379,6});
	auto bank = m.menuView.copyBank();
	assert(bank[379].favorite && bank[379].category == 6 && !strcmp(bank[379].name, "My STEP"));
	run({E::Load,379}); assert(m.slot == 379 && m.set.bank[0] == 7);
	for (int n : {64,128,384}) {
		auto original = m.menuView.copyBank();
		auto edit = original;
		edit.resize(n);
		std::strcpy(edit[n-1].name,"Imported");
		json_t* root = json_object();
		json_object_set_new(root,"presets",m.bankToJson(edit));
		E imp(E::Import);
		imp.bank = m.menuView.copyBank();
		imp.bank.resize(n);
		m.readBank(root,imp.bank);
		json_decref(root);
		run(std::move(imp));
		auto result = m.menuView.copyBank();
		assert(!strcmp(result[n-1].name,"Imported"));
		for(int j=n;j<384;j++) assert(!strcmp(result[j].name,original[j].name));
		auto* pub=m.bankToJson(result);
		auto* state=m.dataToJson();
		assert(json_equal(pub,json_object_get(state,"presets")));
		json_decref(pub);json_decref(state);
	}
	for (int k = 1; k <= 3; ++k) {
		E w(E::LoadWave);
		w.samples.resize(4096);
		for(int i=0;i<4096;i++) w.samples[i]=std::sin(k*2*M_PI*i/512);
		w.custom.reset(new Tables); w.custom->build(w.samples.data());
		run(std::move(w));
		float x[4096]; m.menuView.copyOsc1(x);
		assert(m.menuView.get().custom && m.set.bank[0]==NB);
		for(int i=0;i<8;i++) assert(!std::memcmp(m.wave->get(0,i,0),x+512*i,512*sizeof(float)));
		for(auto& v:m.voices) assert(v.userTable==m.wave.get());
	}
	for(unsigned i=0;i<M::EDIT_COUNT;i++) {bool ok=m.enqueue({E::Join,int(i%16)});assert(ok);}
	assert(!m.enqueue({E::Join,0}));
	for(unsigned i=0;i<M::EDIT_COUNT;i++) {m.process(args);assert(m.set.combo==int(i%16));}
	for(int j=0;j<100;j++)run({E::MacroRoute,0});
	assert(m.enqueue({E::Join,7})); m.processBypass(args); assert(m.set.combo==7);
	assert(m.enqueue({E::Join,3})); assert(m.enqueue({E::Save,70}));
	m.flushEdits(); assert(m.menuView.get().slot==70 && m.menuView.copyBank()[70].s.combo==3);
	auto saved=m.dataToJson();
	assert(m.enqueue({E::Join,4}));m.dataFromJson(saved);json_decref(saved);
	m.process(args); assert(m.set.combo==3);
	m.onReset(); assert(m.menuView.get().slot==0 && !m.menuView.copyBank()[379].favorite);
	puts("PASS menu order, overflow, bypass, restore, reset, undo/redo, A/B, favorites, 64/128/384 banks, 3 WAV replacements");
}
static void stress(const std::string& kind) {
	M m;
	init(m, 1, gemina::NORMAL);
	Args args{48000,1.f/48000,0};
	for(int i=0;i<512;i++)tick(m,args,false);
	auto start=m.displayCounter;
	auto saved=m.dataToJson();
	std::atomic<int> blocks{0};
	int actions=0;
	std::thread ui([&] {
		for(int i=0;i<20;i++) {
			while(blocks.load()<43+71*i)std::this_thread::sleep_for(std::chrono::microseconds(80));
			if(kind=="export") {
				auto* bank=m.bankToJson(m.menuView.copyBank());
				assert(json_array_size(bank)==384);json_decref(bank);
			} else if(kind=="import") {
				E edit(E::Import);
				edit.bank=m.menuView.copyBank();
				m.readBank(saved,edit.bank);
				bool ok=m.enqueue(std::move(edit));assert(ok);
			} else {
				int id=0;auto snapshot=m.menuView.copyBank(&id);assert(snapshot[id].category>=0);
			}
			++actions;
		}
	});
	using Clock=std::chrono::steady_clock;
	auto t0=Clock::now();
	int pulses=0;
	for(int b=0;b<1500;b++) {
		std::this_thread::sleep_until(t0+std::chrono::nanoseconds((int64_t)b*64000000000LL/48000));
		for(int j=0;j<64;j++) {
			int k=(b*64+j)%240;
			if(k==0)pulses++;
			tick(m,args,k<48);
			assert(m.slot==pulses%5);
			++args.frame;
		}
		blocks.store(b+1);
	}
	ui.join();json_decref(saved);
	assert(actions==20 && pulses==400 && m.displayCounter-start==96000);
	m.flushEdits();assert(m.editRead.load()==m.editWrite.load());
	printf("PASS %s actions=%d frames=96000 skipped=0 pulses=%d missed=0\n",kind.c_str(),actions,pulses);
}
int main() {
	for(int n:{1,16})for(int q:{0,1,2})pulse(n,q);
	edits();
	for(auto op:{"export","import","search"})stress(op);
}
