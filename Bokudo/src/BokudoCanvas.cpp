#include "plugin.hpp"
#include <vector>
#include <cmath>

// ============================================================================
// Brush Simulation - Ported from Design-sho-do
// ============================================================================

// 筆圧曲線（Hermite補間）
inline float pressureCurve(float p) {
    return p * p * (3.0f - 2.0f * p);
}

// 線形補間
inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// 入り抜き補正
inline float calculateTaperFactor(float progress, float taperStart, float taperEnd) {
    if (progress < taperStart) {
        float t = progress / taperStart;
        return t * (2.0f - t);  // ease-out quad
    }
    if (progress > 1.0f - taperEnd) {
        float t = (progress - (1.0f - taperEnd)) / taperEnd;
        return 1.0f - t * t * 0.9f;  // ease-in quad
    }
    return 1.0f;
}

// 描画ポイント構造体
struct StrokePoint {
    float x;
    float y;
    float pressure;
    float width;
    float opacity;
};

// ============================================================================
// Bokudo Canvas Module
// ============================================================================

struct BokudoCanvas : Module {
    enum ParamId {
        SIZE_PARAM,
        INK_DENSITY_PARAM,
        SMOOTHING_PARAM,
        PRESSURE_SENS_PARAM,
        PARAMS_LEN
    };
    enum InputId {
        X_INPUT,
        Y_INPUT,
        PRESSURE_INPUT,
        GATE_INPUT,
        INPUTS_LEN
    };
    enum OutputId {
        OUTPUTS_LEN
    };
    enum LightId {
        GATE_LIGHT,
        LIGHTS_LEN
    };

    // 描画データ
    std::vector<StrokePoint> strokePoints;
    std::vector<std::vector<StrokePoint>> finishedStrokes;

    // 状態管理
    bool gateHigh = false;
    float prevX = 0.f;
    float prevY = 0.f;
    int strokePointCount = 0;

    // キャンバスサイズ（モジュール内ピクセル）
    static constexpr float CANVAS_SIZE = 200.f;

    BokudoCanvas() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

        configParam(SIZE_PARAM, 1.f, 50.f, 15.f, "Brush Size", " px");
        configParam(INK_DENSITY_PARAM, 0.f, 1.f, 0.8f, "Ink Density", "%", 0.f, 100.f);
        configParam(SMOOTHING_PARAM, 0.f, 1.f, 0.3f, "Smoothing", "%", 0.f, 100.f);
        configParam(PRESSURE_SENS_PARAM, 0.f, 1.f, 0.7f, "Pressure Sensitivity", "%", 0.f, 100.f);

        configInput(X_INPUT, "X Position CV (-5V to +5V)");
        configInput(Y_INPUT, "Y Position CV (-5V to +5V)");
        configInput(PRESSURE_INPUT, "Pressure CV (0V to 10V)");
        configInput(GATE_INPUT, "Gate (brush down)");

        configLight(GATE_LIGHT, "Gate Active");
    }

    void process(const ProcessArgs& args) override {
        // CV入力を読み取り（-5V〜+5V → 0〜CANVAS_SIZE）
        float x = (inputs[X_INPUT].getVoltage() + 5.f) / 10.f * CANVAS_SIZE;
        float y = (inputs[Y_INPUT].getVoltage() + 5.f) / 10.f * CANVAS_SIZE;

        // 範囲制限
        x = clamp(x, 0.f, CANVAS_SIZE);
        y = clamp(y, 0.f, CANVAS_SIZE);

        // 筆圧（0V〜10V → 0〜1）
        float rawPressure = inputs[PRESSURE_INPUT].getVoltage() / 10.f;
        rawPressure = clamp(rawPressure, 0.f, 1.f);

        // Gate処理
        bool gate = inputs[GATE_INPUT].getVoltage() > 1.f;
        lights[GATE_LIGHT].setBrightness(gate ? 1.f : 0.f);

        // パラメータ取得
        float baseSize = params[SIZE_PARAM].getValue();
        float inkDensity = params[INK_DENSITY_PARAM].getValue();
        float smoothing = params[SMOOTHING_PARAM].getValue();
        float pressureSens = params[PRESSURE_SENS_PARAM].getValue();

        // Gate立ち上がり（新しいストローク開始）
        if (gate && !gateHigh) {
            strokePoints.clear();
            strokePointCount = 0;
        }

        // Gate中（描画中）
        if (gate) {
            // スムージング適用
            if (strokePointCount > 0) {
                x = lerp(x, prevX, smoothing);
                y = lerp(y, prevY, smoothing);
            }

            // 筆圧感度を適用
            float adjustedPressure = lerp(0.5f, rawPressure, pressureSens);
            float curve = pressureCurve(adjustedPressure);

            // 入り抜き補正（簡易版：最初の10ポイントと仮定終了時）
            float progress = (strokePointCount < 100) ? strokePointCount / 100.f : 1.f;
            float taperFactor = calculateTaperFactor(progress, 0.1f, 0.15f);

            // 線幅計算
            float minWidth = 0.2f;
            float maxWidth = 1.0f;
            float widthRatio = lerp(minWidth, maxWidth, curve) * taperFactor;
            float width = baseSize * widthRatio;

            // 透明度
            float opacity = inkDensity * taperFactor;

            // ポイント追加
            StrokePoint point = {x, y, adjustedPressure, width, opacity};
            strokePoints.push_back(point);
            strokePointCount++;

            prevX = x;
            prevY = y;
        }

        // Gate立ち下がり（ストローク終了）
        if (!gate && gateHigh) {
            if (!strokePoints.empty()) {
                finishedStrokes.push_back(strokePoints);
                strokePoints.clear();
            }
        }

        gateHigh = gate;
    }

    void clearCanvas() {
        strokePoints.clear();
        finishedStrokes.clear();
        strokePointCount = 0;
    }

    // セーブ/ロード
    json_t* dataToJson() override {
        json_t* rootJ = json_object();
        // ストロークデータを保存（簡略化：サイズのみ）
        json_object_set_new(rootJ, "strokeCount", json_integer(finishedStrokes.size()));
        return rootJ;
    }

    void dataFromJson(json_t* rootJ) override {
        // 今回は復元しない（クリア状態で開始）
        clearCanvas();
    }
};

// ============================================================================
// Canvas Drawing Widget
// ============================================================================

struct BokudoCanvasDisplay : widget::OpaqueWidget {
    BokudoCanvas* module = nullptr;

    void draw(const DrawArgs& args) override {
        // 背景（和紙風）
        nvgBeginPath(args.vg);
        nvgRect(args.vg, 0, 0, box.size.x, box.size.y);
        nvgFillColor(args.vg, nvgRGB(250, 249, 247));
        nvgFill(args.vg);

        // 枠線
        nvgStrokeColor(args.vg, nvgRGB(200, 200, 200));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);

        if (!module) return;

        // スケール計算（モジュールCANVAS_SIZE → ウィジェットサイズ）
        float scale = box.size.x / BokudoCanvas::CANVAS_SIZE;

        // 完了したストロークを描画
        for (const auto& stroke : module->finishedStrokes) {
            drawStroke(args.vg, stroke, scale);
        }

        // 現在のストロークを描画
        if (!module->strokePoints.empty()) {
            drawStroke(args.vg, module->strokePoints, scale);
        }
    }

    void drawStroke(NVGcontext* vg, const std::vector<StrokePoint>& points, float scale) {
        if (points.size() < 2) return;

        for (size_t i = 1; i < points.size(); i++) {
            const StrokePoint& prev = points[i - 1];
            const StrokePoint& curr = points[i];

            // 2点間の距離
            float dx = curr.x - prev.x;
            float dy = curr.y - prev.y;
            float dist = std::sqrt(dx * dx + dy * dy);

            // 円形スタンプで補間描画
            int steps = std::max(1, (int)std::ceil(dist * scale / 2.f));

            for (int j = 0; j <= steps; j++) {
                float t = (float)j / steps;
                float x = lerp(prev.x, curr.x, t) * scale;
                float y = lerp(prev.y, curr.y, t) * scale;
                float width = lerp(prev.width, curr.width, t) * scale;
                float opacity = lerp(prev.opacity, curr.opacity, t);

                // 墨色で描画
                nvgBeginPath(vg);
                nvgCircle(vg, x, y, width / 2.f);
                nvgFillColor(vg, nvgRGBA(41, 37, 36, (int)(opacity * 255)));
                nvgFill(vg);
            }
        }
    }
};

// ============================================================================
// Module Widget
// ============================================================================

struct BokudoCanvasWidget : ModuleWidget {
    BokudoCanvasWidget(BokudoCanvas* module) {
        setModule(module);

        // パネルサイズ（20HP = 101.6mm）
        setPanel(createPanel(asset::plugin(pluginInstance, "res/BokudoCanvas.svg")));

        // スクリュー
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

        // キャンバス表示（中央上部）
        BokudoCanvasDisplay* display = createWidget<BokudoCanvasDisplay>(mm2px(Vec(5.f, 15.f)));
        display->box.size = mm2px(Vec(90.f, 90.f));
        display->module = module;
        addChild(display);

        // CV入力ポート（左下）
        float inputY = 112.f;
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(12.f, inputY)), module, BokudoCanvas::X_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(24.f, inputY)), module, BokudoCanvas::Y_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(36.f, inputY)), module, BokudoCanvas::PRESSURE_INPUT));
        addInput(createInputCentered<PJ301MPort>(mm2px(Vec(48.f, inputY)), module, BokudoCanvas::GATE_INPUT));

        // ゲートLED
        addChild(createLightCentered<MediumLight<GreenLight>>(mm2px(Vec(48.f, inputY - 8.f)), module, BokudoCanvas::GATE_LIGHT));

        // パラメータノブ（右下）
        float knobY = 112.f;
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(62.f, knobY)), module, BokudoCanvas::SIZE_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(74.f, knobY)), module, BokudoCanvas::INK_DENSITY_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(86.f, knobY)), module, BokudoCanvas::SMOOTHING_PARAM));
    }

    void appendContextMenu(Menu* menu) override {
        BokudoCanvas* module = dynamic_cast<BokudoCanvas*>(this->module);
        if (!module) return;

        menu->addChild(new MenuSeparator);

        menu->addChild(createMenuItem("Clear Canvas", "",
            [=]() { module->clearCanvas(); }
        ));
    }
};

Model* modelBokudoCanvas = createModel<BokudoCanvas, BokudoCanvasWidget>("BokudoCanvas");
