#include "plugin.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <random>
#include <string>

// Standard module-menu shortcut fallback for keyboard/RackAccess users.
// RackAccess normally handles Command+Enter (Control+Enter on macOS); if its
// key hook is inactive or throws while building a menu, Rack's own key
// dispatch reaches the module widget and opens the same context menu.
static bool warriorIsModuleMenuKey(int key, int mods, int action) {
	if (action != GLFW_PRESS || (key != GLFW_KEY_ENTER && key != GLFW_KEY_KP_ENTER))
		return false;
	int m = mods & RACK_MOD_MASK;
	if (m == RACK_MOD_CTRL)
		return true;
#if defined ARCH_MAC
	if (m == GLFW_MOD_CONTROL)
		return true;
#endif
	return false;
}


// Session Switch (Warrior Audio Labs): compact scene switcher.
// Session Mod's transport and scene/follow-action system reduced
// to its switching job: eight group pass-through channels
// (audio/CV/gates, mono or polyphonic) enabled per group in the
// active scene, with de-click smoothing. No sequence sources,
// assignables, Burst, or Scene CV. Transport/scene semantics
// inherited from Session Mod (same suite); panel is the suite
// standard 720x380 focused-editor format. Owner-locked design
// 2026-12-15 (SessionSwitch_Design_Spec.md).

static float ssSan(float v) { return std::isfinite(v) ? v : 0.f; }
static float ssClampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

struct SSBpmQuantity : ParamQuantity {
	std::string getDisplayValueString() override;
	float getDisplayValue() override;
	void setDisplayValue(float v) override { setValue(v); }
};

struct SessionSwitch : Module {
	enum ParamId {
		RUN_SWITCH_PARAM, CLOCK_SOURCE_SELECTOR_PARAM, BPM_KNOB_PARAM, CLOCKS_PER_BAR_PARAM,
		RESET_BUTTON_PARAM, FOLLOW_ENABLED_SWITCH_PARAM,
		SCENE_COUNT_PARAM, SELECTED_SCENE_PARAM, ACTIVE_SCENE_PARAM,
		SCENE_LENGTH_PARAM, FOLLOW_ACTION_PARAM, FOLLOW_TARGET_PARAM,
		RANDOM_START_PARAM, RANDOM_END_PARAM,
		GROUP1_ENABLE_PARAM, GROUP2_ENABLE_PARAM, GROUP3_ENABLE_PARAM, GROUP4_ENABLE_PARAM,
		GROUP5_ENABLE_PARAM, GROUP6_ENABLE_PARAM, GROUP7_ENABLE_PARAM, GROUP8_ENABLE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		CLOCK_INPUT, RUN_INPUT, RESET_INPUT,
		SCENE_SELECT_CV_INPUT, BPM_CV_INPUT, FOLLOW_ENABLE_CV_INPUT,
		GROUP1_INPUT, GROUP2_INPUT, GROUP3_INPUT, GROUP4_INPUT,
		GROUP5_INPUT, GROUP6_INPUT, GROUP7_INPUT, GROUP8_INPUT,
		GROUP1_DRY_INPUT, GROUP2_DRY_INPUT, GROUP3_DRY_INPUT, GROUP4_DRY_INPUT,
		GROUP5_DRY_INPUT, GROUP6_DRY_INPUT, GROUP7_DRY_INPUT, GROUP8_DRY_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		CLOCK_OUTPUT, RUN_OUTPUT, RESET_OUTPUT,
		GROUP1_OUTPUT, GROUP2_OUTPUT, GROUP3_OUTPUT, GROUP4_OUTPUT,
		GROUP5_OUTPUT, GROUP6_OUTPUT, GROUP7_OUTPUT, GROUP8_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId { LIGHTS_LEN };

	static constexpr int MAX_SCENES = 64;
	static constexpr int GROUPS = 8;

	enum FollowAction { FOLLOW_NEXT = 0, FOLLOW_PREVIOUS, FOLLOW_REPEAT, FOLLOW_STOP, FOLLOW_JUMP, FOLLOW_RANDOM, FOLLOW_ACTION_LEN };

	struct SceneData {
		int lengthBars = 8;
		int followAction = FOLLOW_NEXT;
		int followTarget = 0;
		int randomRangeStart = 0;
		int randomRangeEnd = 15;
		bool groupEnabled[GROUPS] = {true, true, true, true, true, true, true, true};
	};
	SceneData scenes[MAX_SCENES];

	bool running = false;
	int clockCountInBar = 0;
	int barsInScene = 0;
	int prevActiveScene = 0;
	int lastSelected = -1;
	float internalClockPhase = 0.f;
	float effBpmSnapshot = 120.f;
	dsp::SchmittTrigger clockInTrig, runInTrig, resetInTrig;
	dsp::SchmittTrigger resetBtnTrig;
	dsp::PulseGenerator clockPulse, resetPulse;
	float groupGain[GROUPS] = {};
	bool groupBypass[GROUPS] = {false, false, false, false, false, false, false, false};
	float groupBypassMix[GROUPS] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
	int groupOutputMode = 0; // 0 = Gate (Session Mod style), 1 = Pass-through
	std::mt19937 rng{0x53535549u};
	std::recursive_mutex dataMutex;

	static SceneData defaultScene(int i) {
		SceneData s;
		s.lengthBars = 8;
		s.followAction = FOLLOW_NEXT;
		s.followTarget = (i + 1) % MAX_SCENES;
		s.randomRangeStart = 0;
		s.randomRangeEnd = 15;
		for (int g = 0; g < GROUPS; g++) s.groupEnabled[g] = true;
		return s;
	}
	void initScenes() {
		for (int i = 0; i < MAX_SCENES; i++) scenes[i] = defaultScene(i);
	}

	float paramVal(int id) { return ssSan(params[id].getValue()); }
	int sceneCount() {
		int v = (int) std::round(ssSan(params[SCENE_COUNT_PARAM].getValue()));
		return v < 1 ? 1 : (v > MAX_SCENES ? MAX_SCENES : v);
	}
	int selectedScene() {
		int v = (int) std::round(ssSan(params[SELECTED_SCENE_PARAM].getValue()));
		int hi = sceneCount() - 1;
		return v < 0 ? 0 : (v > hi ? hi : v);
	}
	int activeScene() {
		int v = (int) std::round(ssSan(params[ACTIVE_SCENE_PARAM].getValue()));
		int hi = sceneCount() - 1;
		return v < 0 ? 0 : (v > hi ? hi : v);
	}
	float computeEffBpm() {
		float bpm = ssClampf(paramVal(BPM_KNOB_PARAM), 30.f, 300.f);
		if (inputs[BPM_CV_INPUT].isConnected()) {
			float v = ssSan(inputs[BPM_CV_INPUT].getVoltage(0));
			if (!std::isfinite(v)) v = 0.f;
			bpm += ssClampf(v / 10.f, -1.f, 1.f) * 135.f;
		}
		return ssClampf(bpm, 30.f, 300.f);
	}
	bool followActionsEnabled() {
		if (inputs[FOLLOW_ENABLE_CV_INPUT].isConnected()) {
			float v = ssSan(inputs[FOLLOW_ENABLE_CV_INPUT].getVoltage(0));
			return std::isfinite(v) && v >= 1.f;
		}
		return paramVal(FOLLOW_ENABLED_SWITCH_PARAM) > 0.5f;
	}

	SessionSwitch() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configSwitch(RUN_SWITCH_PARAM, 0.f, 1.f, 0.f, "Run", {"Off", "On"});
		configSwitch(CLOCK_SOURCE_SELECTOR_PARAM, 0.f, 1.f, 0.f, "Clock Source", {"Internal", "External"});
		configParam<SSBpmQuantity>(BPM_KNOB_PARAM, 30.f, 300.f, 120.f, "BPM", " BPM");
		configParam(CLOCKS_PER_BAR_PARAM, 1.f, 16.f, 16.f, "Clocks per Bar");
		getParamQuantity(CLOCKS_PER_BAR_PARAM)->snapEnabled = true;
		configButton(RESET_BUTTON_PARAM, "Reset");
		configSwitch(FOLLOW_ENABLED_SWITCH_PARAM, 0.f, 1.f, 1.f, "Follow Actions Enabled", {"Off", "On"});
		configParam(SCENE_COUNT_PARAM, 1.f, MAX_SCENES, 16.f, "Scene Count", " scenes");
		getParamQuantity(SCENE_COUNT_PARAM)->snapEnabled = true;
		configParam(SELECTED_SCENE_PARAM, 0.f, MAX_SCENES - 1, 0.f, "Selected Scene");
		getParamQuantity(SELECTED_SCENE_PARAM)->snapEnabled = true;
		getParamQuantity(SELECTED_SCENE_PARAM)->displayOffset = 1.f;
		configParam(ACTIVE_SCENE_PARAM, 0.f, MAX_SCENES - 1, 0.f, "Active Scene");
		getParamQuantity(ACTIVE_SCENE_PARAM)->snapEnabled = true;
		getParamQuantity(ACTIVE_SCENE_PARAM)->displayOffset = 1.f;
		configParam(SCENE_LENGTH_PARAM, 1.f, 64.f, 8.f, "Scene Length", " bars");
		getParamQuantity(SCENE_LENGTH_PARAM)->snapEnabled = true;
		configSwitch(FOLLOW_ACTION_PARAM, 0.f, FOLLOW_ACTION_LEN - 1, 0.f, "Follow Action",
			{"Next", "Previous", "Repeat", "Stop", "Jump to Scene", "Random Scene"});
		configParam(FOLLOW_TARGET_PARAM, 0.f, MAX_SCENES - 1, 0.f, "Follow Target Scene");
		getParamQuantity(FOLLOW_TARGET_PARAM)->snapEnabled = true;
		getParamQuantity(FOLLOW_TARGET_PARAM)->displayOffset = 1.f;
		configParam(RANDOM_START_PARAM, 0.f, MAX_SCENES - 1, 0.f, "Random Range Start Scene");
		getParamQuantity(RANDOM_START_PARAM)->snapEnabled = true;
		getParamQuantity(RANDOM_START_PARAM)->displayOffset = 1.f;
		configParam(RANDOM_END_PARAM, 0.f, MAX_SCENES - 1, 15.f, "Random Range End Scene");
		getParamQuantity(RANDOM_END_PARAM)->snapEnabled = true;
		getParamQuantity(RANDOM_END_PARAM)->displayOffset = 1.f;
		for (int g = 0; g < GROUPS; g++)
			configSwitch(GROUP1_ENABLE_PARAM + g, 0.f, 1.f, 1.f,
				string::f("Scene Group %d Enabled", g + 1), {"Off", "On"});
		configInput(CLOCK_INPUT, "Clock Input");
		configInput(RUN_INPUT, "Run Input");
		configInput(RESET_INPUT, "Reset Input");
		configInput(SCENE_SELECT_CV_INPUT, "Scene Select CV Input");
		configInput(BPM_CV_INPUT, "BPM CV Input");
		configInput(FOLLOW_ENABLE_CV_INPUT, "Follow Enable CV Input");
		configInput(GROUP1_INPUT, "Group 1 Input");
		configInput(GROUP2_INPUT, "Group 2 Input");
		configInput(GROUP3_INPUT, "Group 3 Input");
		configInput(GROUP4_INPUT, "Group 4 Input");
		configInput(GROUP5_INPUT, "Group 5 Input");
		configInput(GROUP6_INPUT, "Group 6 Input");
		configInput(GROUP7_INPUT, "Group 7 Input");
		configInput(GROUP8_INPUT, "Group 8 Input");
		configInput(GROUP1_DRY_INPUT, "Group 1 Dry Input");
		configInput(GROUP2_DRY_INPUT, "Group 2 Dry Input");
		configInput(GROUP3_DRY_INPUT, "Group 3 Dry Input");
		configInput(GROUP4_DRY_INPUT, "Group 4 Dry Input");
		configInput(GROUP5_DRY_INPUT, "Group 5 Dry Input");
		configInput(GROUP6_DRY_INPUT, "Group 6 Dry Input");
		configInput(GROUP7_DRY_INPUT, "Group 7 Dry Input");
		configInput(GROUP8_DRY_INPUT, "Group 8 Dry Input");
		configOutput(CLOCK_OUTPUT, "Clock Output");
		configOutput(RUN_OUTPUT, "Run Output");
		configOutput(RESET_OUTPUT, "Reset Output");
		configOutput(GROUP1_OUTPUT, "Group 1 Output");
		configOutput(GROUP2_OUTPUT, "Group 2 Output");
		configOutput(GROUP3_OUTPUT, "Group 3 Output");
		configOutput(GROUP4_OUTPUT, "Group 4 Output");
		configOutput(GROUP5_OUTPUT, "Group 5 Output");
		configOutput(GROUP6_OUTPUT, "Group 6 Output");
		configOutput(GROUP7_OUTPUT, "Group 7 Output");
		configOutput(GROUP8_OUTPUT, "Group 8 Output");
		initScenes();
		syncEditorFromScene(0);
		lastSelected = 0;
	}

	// ---- Focused scene editor sync (Session Mod pattern) ----
	void syncEditorFromScene(int i) {
		i = i < 0 ? 0 : (i >= MAX_SCENES ? MAX_SCENES - 1 : i);
		const SceneData& s = scenes[i];
		params[SCENE_LENGTH_PARAM].setValue((float) s.lengthBars);
		params[FOLLOW_ACTION_PARAM].setValue((float) s.followAction);
		params[FOLLOW_TARGET_PARAM].setValue((float) s.followTarget);
		params[RANDOM_START_PARAM].setValue((float) s.randomRangeStart);
		params[RANDOM_END_PARAM].setValue((float) s.randomRangeEnd);
		for (int g = 0; g < GROUPS; g++)
			params[GROUP1_ENABLE_PARAM + g].setValue(s.groupEnabled[g] ? 1.f : 0.f);
	}
	void applyEditorToScene(int i) {
		i = i < 0 ? 0 : (i >= MAX_SCENES ? MAX_SCENES - 1 : i);
		SceneData& s = scenes[i];
		auto clampI = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
		s.lengthBars = clampI((int) std::round(paramVal(SCENE_LENGTH_PARAM)), 1, 64);
		s.followAction = clampI((int) std::round(paramVal(FOLLOW_ACTION_PARAM)), 0, FOLLOW_ACTION_LEN - 1);
		s.followTarget = clampI((int) std::round(paramVal(FOLLOW_TARGET_PARAM)), 0, MAX_SCENES - 1);
		s.randomRangeStart = clampI((int) std::round(paramVal(RANDOM_START_PARAM)), 0, MAX_SCENES - 1);
		s.randomRangeEnd = clampI((int) std::round(paramVal(RANDOM_END_PARAM)), 0, MAX_SCENES - 1);
		for (int g = 0; g < GROUPS; g++)
			s.groupEnabled[g] = paramVal(GROUP1_ENABLE_PARAM + g) > 0.5f;
	}

	void startScene(int i) {
		int sc = sceneCount();
		i = i < 0 ? 0 : (i > sc - 1 ? sc - 1 : i);
		params[ACTIVE_SCENE_PARAM].setValue((float) i);
		clockCountInBar = 0;
		barsInScene = 0;
		prevActiveScene = i;
	}
	void doReset() {
		internalClockPhase = 0.f;
		clockCountInBar = 0;
		barsInScene = 0;
		resetPulse.trigger(0.001f);
		params[ACTIVE_SCENE_PARAM].setValue(0.f);
		prevActiveScene = 0;
	}
	int randomSceneInRange(int cur) {
		int sc = sceneCount();
		int a = scenes[cur].randomRangeStart;
		int b = scenes[cur].randomRangeEnd;
		a = a < 0 ? 0 : (a > sc - 1 ? sc - 1 : a);
		b = b < 0 ? 0 : (b > sc - 1 ? sc - 1 : b);
		if (b < a) std::swap(a, b);
		return std::uniform_int_distribution<int>(a, b)(rng);
	}
	void advanceScene() {
		int sc = sceneCount();
		int cur = activeScene();
		switch (scenes[cur].followAction) {
			case FOLLOW_NEXT: startScene((cur + 1) % sc); break;
			case FOLLOW_PREVIOUS: startScene((cur + sc - 1) % sc); break;
			case FOLLOW_REPEAT: startScene(cur); break;
			case FOLLOW_STOP: running = false; break;
			case FOLLOW_JUMP: {
				int t = scenes[cur].followTarget;
				startScene(t < 0 ? 0 : (t > sc - 1 ? sc - 1 : t));
				break;
			}
			case FOLLOW_RANDOM: startScene(randomSceneInRange(cur)); break;
			default: startScene((cur + 1) % sc); break;
		}
	}
	void onClockTick() {
		if (!running) return;
		int cur = activeScene();
		clockCountInBar++;
		int cpb = (int) std::round(paramVal(CLOCKS_PER_BAR_PARAM));
		cpb = cpb < 1 ? 1 : (cpb > 16 ? 16 : cpb);
		if (clockCountInBar >= cpb) {
			clockCountInBar = 0;
			barsInScene++;
			int lenBars = scenes[cur].lengthBars;
			lenBars = lenBars < 1 ? 1 : (lenBars > 64 ? 64 : lenBars);
			if (barsInScene >= lenBars) {
				if (followActionsEnabled())
					advanceScene();
				else
					barsInScene = lenBars;
			}
		}
	}

	void process(const ProcessArgs& args) override {
		std::lock_guard<std::recursive_mutex> lock(dataMutex);
		int sc = sceneCount();
		if (params[SELECTED_SCENE_PARAM].getValue() > (float) (sc - 1))
			params[SELECTED_SCENE_PARAM].setValue((float) (sc - 1));
		if (params[ACTIVE_SCENE_PARAM].getValue() > (float) (sc - 1))
			params[ACTIVE_SCENE_PARAM].setValue((float) (sc - 1));

		int sel = selectedScene();
		if (sel != lastSelected) {
			syncEditorFromScene(sel);
			lastSelected = sel;
		} else {
			applyEditorToScene(sel);
		}

		// Run/reset. Run input follows gate when connected (high = run, low = stop).
		// When no run input is connected, Run switch controls playback.
		{
			bool wantRun = false;
			if (inputs[RUN_INPUT].isConnected()) {
				wantRun = ssSan(inputs[RUN_INPUT].getVoltage(0)) >= 1.f;
				params[RUN_SWITCH_PARAM].setValue(wantRun ? 1.f : 0.f);
			} else {
				wantRun = paramVal(RUN_SWITCH_PARAM) > 0.5f;
			}
			if (wantRun != running) {
				running = wantRun;
				if (running && barsInScene == 0 && clockCountInBar == 0)
					startScene(activeScene());
			}
		}
		if (resetBtnTrig.process(paramVal(RESET_BUTTON_PARAM)))
			doReset();
		if (resetInTrig.process(ssSan(inputs[RESET_INPUT].getVoltage(0))))
			doReset();

		// Scene Select CV: direct stepped override of Active Scene (Session Mod formula).
		if (inputs[SCENE_SELECT_CV_INPUT].isConnected()) {
			float v = ssSan(inputs[SCENE_SELECT_CV_INPUT].getVoltage(0));
			if (!std::isfinite(v)) v = 0.f;
			int idx = (int) std::floor((v / 10.f) * (float) sc);
			idx = idx < 0 ? 0 : (idx > sc - 1 ? sc - 1 : idx);
			if ((int) std::round(params[ACTIVE_SCENE_PARAM].getValue()) != idx)
				params[ACTIVE_SCENE_PARAM].setValue((float) idx);
		}

		effBpmSnapshot = computeEffBpm();

		// Clock (Session Mod semantics).
		bool clockTick = false;
		bool internal = paramVal(CLOCK_SOURCE_SELECTOR_PARAM) < 0.5f;
		if (internal) {
			(void) clockInTrig.process(ssSan(inputs[CLOCK_INPUT].getVoltage(0)));
			if (running) {
				int cpb = (int) std::round(paramVal(CLOCKS_PER_BAR_PARAM));
				cpb = cpb < 1 ? 1 : (cpb > 16 ? 16 : cpb);
				float pulsesPerSecond = (effBpmSnapshot / 60.f) * ((float) cpb / 4.f);
				internalClockPhase += pulsesPerSecond * args.sampleTime;
				if (internalClockPhase >= 1.f) {
					internalClockPhase -= std::floor(internalClockPhase);
					clockTick = true;
					clockPulse.trigger(0.001f);
				}
			} else {
				internalClockPhase = 0.f;
			}
		} else {
			if (clockInTrig.process(ssSan(inputs[CLOCK_INPUT].getVoltage(0)))) {
				clockTick = true;
				clockPulse.trigger(0.001f);
			}
		}
		if (clockTick)
			onClockTick();

		// Keep Run switch in sync when Follow Stop stops playback.
		if ((paramVal(RUN_SWITCH_PARAM) > 0.5f) != running)
			params[RUN_SWITCH_PARAM].setValue(running ? 1.f : 0.f);

		// Manual Active Scene change resets bar counters (Session Mod).
		int cur = activeScene();
		if (cur != prevActiveScene) {
			clockCountInBar = 0;
			barsInScene = 0;
			prevActiveScene = cur;
		}

		bool clockGate = clockPulse.process(args.sampleTime);
		bool resetGate = resetPulse.process(args.sampleTime);
		outputs[CLOCK_OUTPUT].setVoltage(clockGate ? 10.f : 0.f);
		outputs[RUN_OUTPUT].setVoltage(running ? 10.f : 0.f);
		outputs[RESET_OUTPUT].setVoltage(resetGate ? 10.f : 0.f);

		// Group outputs.
		// Mode 0 (default): Gate (Session Mod style) - 10V when running and group enabled, else 0V.
		// Mode 1: Pass-through - input signal passed when enabled, with optional dry/bypass.
		float sr = args.sampleRate > 0.f ? args.sampleRate : 44100.f;
		float coeff = 1.f - std::exp(-1.f / (0.005f * sr));
		const SceneData& s = scenes[cur];
		for (int g = 0; g < GROUPS; g++) {
			int outId = GROUP1_OUTPUT + g;
			if (groupOutputMode == 0) {
				outputs[outId].setChannels(1);
				outputs[outId].setVoltage((running && s.groupEnabled[g]) ? 10.f : 0.f);
				groupGain[g] = (running && s.groupEnabled[g]) ? 1.f : 0.f;
				groupBypassMix[g] = 0.f;
				continue;
			}
			float target = (running && s.groupEnabled[g]) ? 1.f : 0.f;
			groupGain[g] += (target - groupGain[g]) * coeff;
			if (!std::isfinite(groupGain[g]))
				groupGain[g] = target;
			int inId = GROUP1_INPUT + g;
			int dryId = GROUP1_DRY_INPUT + g;
			bool dryConn = inputs[dryId].isConnected();
			bool inConn = inputs[inId].isConnected();
			float targetBypass = (groupBypass[g] && dryConn) ? 1.f : 0.f;
			groupBypassMix[g] += (targetBypass - groupBypassMix[g]) * coeff;
			if (!std::isfinite(groupBypassMix[g]))
				groupBypassMix[g] = targetBypass;
			float mix = ssClampf(groupBypassMix[g], 0.f, 1.f);
			int ch = 1;
			if (mix >= 0.999f && dryConn) ch = inputs[dryId].getChannels();
			else if (mix <= 0.001f && inConn) ch = inputs[inId].getChannels();
			else ch = std::max(dryConn ? inputs[dryId].getChannels() : 0, inConn ? inputs[inId].getChannels() : 0);
			ch = ch < 1 ? 1 : (ch > 16 ? 16 : ch);
			outputs[outId].setChannels(ch);
			for (int c = 0; c < ch; c++) {
				float normalV = inConn ? ssSan(inputs[inId].getVoltage(c)) : 0.f;
				float dryV = dryConn ? ssSan(inputs[dryId].getVoltage(c)) : 0.f;
				float v = normalV * (1.f - mix) + dryV * mix;
				outputs[outId].setVoltage(ssClampf(v * groupGain[g], -10.f, 10.f), c);
			}
		}
	}

	json_t* dataToJson() override {
		std::lock_guard<std::recursive_mutex> lock(dataMutex);
		int sel = selectedScene();
		applyEditorToScene(sel);
		json_t* rootJ = json_object();
		json_t* scenesJ = json_array();
		for (int i = 0; i < MAX_SCENES; i++) {
			const SceneData& s = scenes[i];
			json_t* o = json_object();
			json_object_set_new(o, "lengthBars", json_integer(s.lengthBars));
			json_object_set_new(o, "followAction", json_integer(s.followAction));
			json_object_set_new(o, "followTarget", json_integer(s.followTarget));
			json_object_set_new(o, "randomStart", json_integer(s.randomRangeStart));
			json_object_set_new(o, "randomEnd", json_integer(s.randomRangeEnd));
			json_t* ge = json_array();
			for (int g = 0; g < GROUPS; g++)
				json_array_append_new(ge, json_boolean(s.groupEnabled[g]));
			json_object_set_new(o, "groupEnabled", ge);
			json_array_append_new(scenesJ, o);
		}
		json_object_set_new(rootJ, "scenes", scenesJ);
		json_t* gb = json_array();
		for (int g = 0; g < GROUPS; g++)
			json_array_append_new(gb, json_boolean(groupBypass[g]));
		json_object_set_new(rootJ, "groupBypass", gb);
		json_object_set_new(rootJ, "groupOutputMode", json_integer(groupOutputMode));
		return rootJ;
	}

	void onReset() override {
		Module::onReset();
		std::lock_guard<std::recursive_mutex> lock(dataMutex);
		initScenes();
		running = false;
		clockCountInBar = 0;
		barsInScene = 0;
		prevActiveScene = 0;
		lastSelected = -1;
		internalClockPhase = 0.f;
		effBpmSnapshot = 120.f;
		clockInTrig.reset();
		runInTrig.reset();
		resetInTrig.reset();
		resetBtnTrig.reset();
		clockPulse.reset();
		resetPulse.reset();
		for (int g = 0; g < GROUPS; g++) { groupGain[g] = 0.f; groupBypass[g] = false; groupBypassMix[g] = 0.f; }
		groupOutputMode = 0;
		syncEditorFromScene(0);
		lastSelected = 0;
	}

	void dataFromJson(json_t* rootJ) override {
		Module::dataFromJson(rootJ);
		std::lock_guard<std::recursive_mutex> lock(dataMutex);
		initScenes();
		running = paramVal(RUN_SWITCH_PARAM) > 0.5f;
		clockCountInBar = 0;
		barsInScene = 0;
		internalClockPhase = 0.f;
		effBpmSnapshot = 120.f;
		clockInTrig.reset();
		runInTrig.reset();
		resetInTrig.reset();
		resetBtnTrig.reset();
		clockPulse.reset();
		resetPulse.reset();
		for (int g = 0; g < GROUPS; g++) { groupGain[g] = 0.f; groupBypass[g] = false; groupBypassMix[g] = 0.f; }
		groupOutputMode = 0;
		if (rootJ) {
			json_t* scenesJ = json_object_get(rootJ, "scenes");
			if (scenesJ && json_is_array(scenesJ)) {
				auto clampI = [](int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); };
				auto getI = [](json_t* o, const char* key, int dflt) {
					json_t* v = (o && json_is_object(o)) ? json_object_get(o, key) : nullptr;
					return (v && json_is_number(v) && std::isfinite((float) json_number_value(v)))
						? (int) std::round(json_number_value(v)) : dflt;
				};
				for (int i = 0; i < MAX_SCENES && i < (int) json_array_size(scenesJ); i++) {
					json_t* o = json_array_get(scenesJ, i);
					if (!o || !json_is_object(o)) continue;
					SceneData& s = scenes[i];
					s.lengthBars = clampI(getI(o, "lengthBars", s.lengthBars), 1, 64);
					s.followAction = clampI(getI(o, "followAction", s.followAction), 0, FOLLOW_ACTION_LEN - 1);
					s.followTarget = clampI(getI(o, "followTarget", s.followTarget), 0, MAX_SCENES - 1);
					s.randomRangeStart = clampI(getI(o, "randomStart", s.randomRangeStart), 0, MAX_SCENES - 1);
					s.randomRangeEnd = clampI(getI(o, "randomEnd", s.randomRangeEnd), 0, MAX_SCENES - 1);
					json_t* ge = json_object_get(o, "groupEnabled");
					if (ge && json_is_array(ge)) {
						for (int g = 0; g < GROUPS && g < (int) json_array_size(ge); g++) {
							json_t* v = json_array_get(ge, g);
							if (v) s.groupEnabled[g] = json_is_true(v) || (json_is_number(v) && json_number_value(v) != 0.0);
						}
					}
				}
			}
			json_t* gb = json_object_get(rootJ, "groupBypass");
			if (gb && json_is_array(gb)) {
				for (int g = 0; g < GROUPS && g < (int) json_array_size(gb); g++) {
					json_t* v = json_array_get(gb, g);
					if (v) groupBypass[g] = json_is_true(v) || (json_is_number(v) && json_number_value(v) != 0.0);
				}
			}
			json_t* gm = json_object_get(rootJ, "groupOutputMode");
			if (gm && json_is_integer(gm)) {
				int m = (int)json_integer_value(gm);
				groupOutputMode = (m == 1) ? 1 : 0;
			}
		}
		int sel = selectedScene();
		syncEditorFromScene(sel);
		lastSelected = sel;
		prevActiveScene = activeScene();
	}
};

std::string SSBpmQuantity::getDisplayValueString() {
	auto* m = dynamic_cast<SessionSwitch*>(module);
	float bpm = m ? m->computeEffBpm() : getValue();
	return string::f("%.0f BPM", (double) bpm);
}
float SSBpmQuantity::getDisplayValue() {
	auto* m = dynamic_cast<SessionSwitch*>(module);
	return m ? m->computeEffBpm() : getValue();
}

static void ssWithHistory(SessionSwitch* m, const char* name, std::function<void()> fn) {
	json_t* oldJ = m->toJson();
	fn();
	history::ModuleChange* h = new history::ModuleChange;
	h->name = name;
	h->moduleId = m->id;
	h->oldModuleJ = oldJ;
	h->newModuleJ = m->toJson();
	APP->history->push(h);
}

struct SessionSwitchWidget : ModuleWidget {
	SessionSwitchWidget(SessionSwitch* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SessionSwitch.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, box.size.y - RACK_GRID_WIDTH)));

		// Strip y=38
		addParam(createParamCentered<CKSS>(Vec(40.f, 38.f), module, SessionSwitch::RUN_SWITCH_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(95.f, 38.f), module, SessionSwitch::CLOCK_SOURCE_SELECTOR_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(150.f, 38.f), module, SessionSwitch::BPM_KNOB_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(205.f, 38.f), module, SessionSwitch::CLOCKS_PER_BAR_PARAM));
		addParam(createParamCentered<VCVButton>(Vec(260.f, 38.f), module, SessionSwitch::RESET_BUTTON_PARAM));
		addParam(createParamCentered<CKSS>(Vec(315.f, 38.f), module, SessionSwitch::FOLLOW_ENABLED_SWITCH_PARAM));

		// Scene row y=82
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(60.f, 82.f), module, SessionSwitch::SCENE_COUNT_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(140.f, 82.f), module, SessionSwitch::SELECTED_SCENE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(220.f, 82.f), module, SessionSwitch::ACTIVE_SCENE_PARAM));

		// Scene settings row y=125
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(60.f, 125.f), module, SessionSwitch::SCENE_LENGTH_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(140.f, 125.f), module, SessionSwitch::FOLLOW_ACTION_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(220.f, 125.f), module, SessionSwitch::FOLLOW_TARGET_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(300.f, 125.f), module, SessionSwitch::RANDOM_START_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(380.f, 125.f), module, SessionSwitch::RANDOM_END_PARAM));

		// Group enables y=168
		for (int i = 0; i < 8; i++)
			addParam(createParamCentered<CKSS>(Vec(35.f + (float) i * 40.f, 168.f), module, SessionSwitch::GROUP1_ENABLE_PARAM + i));

		// Inputs y=205: utility then group inputs
		addInput(createInputCentered<PJ301MPort>(Vec(30.f, 205.f), module, SessionSwitch::CLOCK_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(64.f, 205.f), module, SessionSwitch::RUN_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(98.f, 205.f), module, SessionSwitch::RESET_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(132.f, 205.f), module, SessionSwitch::SCENE_SELECT_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(166.f, 205.f), module, SessionSwitch::BPM_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(Vec(200.f, 205.f), module, SessionSwitch::FOLLOW_ENABLE_CV_INPUT));
		for (int i = 0; i < 8; i++)
			addInput(createInputCentered<PJ301MPort>(Vec(240.f + (float) i * 34.f, 205.f), module, SessionSwitch::GROUP1_INPUT + i));
		for (int i = 0; i < 8; i++)
			addInput(createInputCentered<PJ301MPort>(Vec(240.f + (float) i * 34.f, 245.f), module, SessionSwitch::GROUP1_DRY_INPUT + i));

		// Outputs y=285: clock/run/reset then group outputs
		addOutput(createOutputCentered<PJ301MPort>(Vec(30.f, 285.f), module, SessionSwitch::CLOCK_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(64.f, 285.f), module, SessionSwitch::RUN_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(98.f, 285.f), module, SessionSwitch::RESET_OUTPUT));
		for (int i = 0; i < 8; i++)
			addOutput(createOutputCentered<PJ301MPort>(Vec(140.f + (float) i * 34.f, 285.f), module, SessionSwitch::GROUP1_OUTPUT + i));
	}

		void onSelectKey(const SelectKeyEvent& e) override {
		if (warriorIsModuleMenuKey(e.key, e.mods, e.action)) {
			createContextMenu();
			e.consume(this);
			return;
		}
		ModuleWidget::onSelectKey(e);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		if (warriorIsModuleMenuKey(e.key, e.mods, e.action)) {
			createContextMenu();
			e.consume(this);
			return;
		}
		ModuleWidget::onHoverKey(e);
	}

void appendContextMenu(Menu* menu) override {
	try {
		auto* m = dynamic_cast<SessionSwitch*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Group output mode", "", [=](Menu* sub) {
			sub->addChild(createMenuItem("Gate (Session Mod style)", CHECKMARK(m->groupOutputMode == 0), [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				m->groupOutputMode = 0;
			}));
			sub->addChild(createMenuItem("Pass-through (input to output)", CHECKMARK(m->groupOutputMode == 1), [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				m->groupOutputMode = 1;
			}));
		}));
		menu->addChild(createSubmenuItem("Bypass (pass-through mode)", "", [=](Menu* sub) {
			for (int g = 0; g < SessionSwitch::GROUPS; g++) {
				int gi = g;
				sub->addChild(createMenuItem(string::f("Group %d Bypass", g + 1), CHECKMARK(m->groupBypass[gi]), [=]() {
					std::lock_guard<std::recursive_mutex> l(m->dataMutex);
					m->groupBypass[gi] = !m->groupBypass[gi];
				}));
			}
		}));
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Copy Selected Scene Settings to All Scenes", "", [=]() {
			ssWithHistory(m, "copy selected scene settings to all scenes", [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				int sel = m->selectedScene();
				m->applyEditorToScene(sel);
				SessionSwitch::SceneData copy = m->scenes[sel];
				for (int i = 0; i < SessionSwitch::MAX_SCENES; i++) m->scenes[i] = copy;
				m->syncEditorFromScene(sel);
				m->lastSelected = sel;
			});
		}));
		menu->addChild(createMenuItem("Reset Selected Scene", "", [=]() {
			ssWithHistory(m, "reset selected scene", [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				int sel = m->selectedScene();
				m->scenes[sel] = SessionSwitch::defaultScene(sel);
				m->syncEditorFromScene(sel);
				m->lastSelected = sel;
			});
		}));
		menu->addChild(createMenuItem("Reset Active Scene", "", [=]() {
			ssWithHistory(m, "reset active scene", [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				int act = m->activeScene();
				m->scenes[act] = SessionSwitch::defaultScene(act);
				if (act == m->selectedScene()) {
					m->syncEditorFromScene(act);
					m->lastSelected = act;
				}
			});
		}));
		menu->addChild(createMenuItem("Reset All Scenes to Defaults", "", [=]() {
			ssWithHistory(m, "reset all scenes to defaults", [=]() {
				std::lock_guard<std::recursive_mutex> l(m->dataMutex);
				m->initScenes();
				int sel = m->selectedScene();
				m->syncEditorFromScene(sel);
				m->lastSelected = sel;
			});
		}));
		menu->addChild(createMenuItem("Select Active Scene", "", [=]() {
			std::lock_guard<std::recursive_mutex> l(m->dataMutex);
			m->params[SessionSwitch::SELECTED_SCENE_PARAM].setValue((float) m->activeScene());
		}));
		} catch (...) {
		// Never throw into Rack menu building (RackAccess catches exceptions).
	}
}
};

Model* modelSessionSwitch = createModel<SessionSwitch, SessionSwitchWidget>("SessionSwitch");
