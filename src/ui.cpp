#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "card_system.hpp"
#include "game.hpp"
#include "raylib.h"
#include "tower_system.hpp"
#include "view.hpp"

namespace {

constexpr int kBarHeight = kWorldH / 14;
constexpr int kMargin = kWorldW / 80;
constexpr int kSlotGap = kMargin / 2;
constexpr int kHudFont = 16;
constexpr int kSlotFont = 12;
constexpr int kHintFont = 15;
constexpr int kButtonFont = 18;
constexpr int kTitleFont = 36;
constexpr int kPromptFont = 20;
constexpr int kCardTitleFont = 18;
constexpr int kCardBodyFont = 14;
constexpr int kSectionFont = 22;
constexpr float kTowerClickRadius = 20.0f;

std::string FitText(const std::string& text, int fontSize, int maxWidth) {
    if (MeasureText(text.c_str(), fontSize) <= maxWidth) {
        return text;
    }
    std::string out = text;
    while (!out.empty() && MeasureText((out + "...").c_str(), fontSize) > maxWidth) {
        out.pop_back();
    }
    return out.empty() ? "..." : out + "...";
}

std::vector<std::string> WrapText(const std::string& text, int fontSize, int maxWidth, int maxLines) {
    std::vector<std::string> lines;
    if (text.empty() || maxWidth <= 0 || maxLines <= 0) {
        return lines;
    }

    std::string current;
    std::size_t pos = 0;
    while (pos < text.size()) {
        while (pos < text.size() && text[pos] == ' ') {
            ++pos;
        }
        if (pos >= text.size()) {
            break;
        }
        std::size_t end = text.find(' ', pos);
        if (end == std::string::npos) {
            end = text.size();
        }
        const std::string word = text.substr(pos, end - pos);
        pos = end;

        const std::string candidate = current.empty() ? word : (current + " " + word);
        if (MeasureText(candidate.c_str(), fontSize) <= maxWidth) {
            current = candidate;
        } else {
            if (!current.empty()) {
                if (static_cast<int>(lines.size()) == maxLines - 1) {
                    lines.push_back(FitText(current + " " + word, fontSize, maxWidth));
                    return lines;
                }
                lines.push_back(current);
                current = word;
            } else {
                if (static_cast<int>(lines.size()) == maxLines - 1) {
                    lines.push_back(FitText(word, fontSize, maxWidth));
                    return lines;
                }
                lines.push_back(FitText(word, fontSize, maxWidth));
                current.clear();
            }
        }
    }
    if (!current.empty()) {
        lines.push_back(FitText(current, fontSize, maxWidth));
    }
    return lines;
}

void DrawWrappedText(const std::string& text, int x, int y, int maxWidth, int maxHeight,
                     int fontSize, Color color) {
    const int lineStep = fontSize + 4;
    const int maxLines = std::max(1, maxHeight / lineStep);
    const std::vector<std::string> lines = WrapText(text, fontSize, maxWidth, maxLines);
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        DrawText(lines[i].c_str(), x, y + i * lineStep, fontSize, color);
    }
}

bool IsOfferVisible(const GameState& state) {
    return (state.phase == Phase::WaveReward || state.phase == Phase::LevelReward) &&
           !state.pending.Active() && state.pendingJoker.empty() && !state.offered.empty();
}

Rectangle StartButtonRect() {
    const float w = static_cast<float>(kWorldW) / 6.0f;
    const float h = static_cast<float>(kBarHeight);
    const float x = static_cast<float>(kWorldW - kMargin) - w;
    const float y = static_cast<float>(kWorldH - kBarHeight) - h - static_cast<float>(kMargin);
    return {x, y, w, h};
}

Rectangle JokerSlotRect(int index) {
    const int areaW = (kWorldW / 2) - kMargin;
    const int slotW = (areaW - kSlotGap * (kMaxJokers - 1)) / kMaxJokers;
    const int slotH = kBarHeight - kMargin;
    const int slotY = (kBarHeight - slotH) / 2;
    const int startX = kWorldW - kMargin - areaW;
    const int x = startX + index * (slotW + kSlotGap);
    return {static_cast<float>(x), static_cast<float>(slotY),
            static_cast<float>(slotW), static_cast<float>(slotH)};
}

Rectangle CardOfferRect(int index, int count) {
    const int safeCount = std::max(1, count);
    const int gap = kMargin * 2;
    const int maxRowW = kWorldW - kMargin * 6;
    const int cardW = std::min(kWorldW / 4, (maxRowW - gap * (safeCount - 1)) / safeCount);
    const int cardH = kWorldH / 2;
    const int totalW = cardW * safeCount + gap * (safeCount - 1);
    const int startX = (kWorldW - totalW) / 2;
    const int y = kBarHeight + (kWorldH - kBarHeight - cardH) / 2 + kMargin;
    const int x = startX + index * (cardW + gap);
    return {static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(cardW), static_cast<float>(cardH)};
}

Rectangle WaitingJokerRect() {
    const int w = kWorldW / 3;
    const int h = kWorldH / 4;
    const int x = (kWorldW - w) / 2;
    const int y = kBarHeight + kMargin * 4;
    return {static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(w), static_cast<float>(h)};
}

Rectangle HeldJokerReplaceRect(int index, int count) {
    const int safeCount = std::max(1, count);
    const int gap = kMargin;
    const int rowW = kWorldW - kMargin * 4;
    const int cardW = (rowW - gap * (safeCount - 1)) / safeCount;
    const int cardH = kWorldH / 3;
    const int totalW = cardW * safeCount + gap * (safeCount - 1);
    const int startX = (kWorldW - totalW) / 2;
    const int y = kBarHeight + kMargin * 6 + kWorldH / 4;
    const int x = startX + index * (cardW + gap);
    return {static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(cardW), static_cast<float>(cardH)};
}

const char* PhaseHint(const GameState& state) {
    switch (state.phase) {
        case Phase::Ready:
            return "Click Start or press Space to begin the wave";
        case Phase::Wave:
            return "Defend the path until the wave ends";
        case Phase::WaveReward:
            return state.pending.Active() ? "Click a tower to apply the card"
                                          : "Choose a reward card";
        case Phase::LevelReward:
            if (!state.pendingJoker.empty()) {
                return "Click a joker slot to replace it";
            }
            return state.pending.Active() ? "Click a tower to apply the card"
                                          : "Choose a joker reward";
        case Phase::Won:
            return "Run complete - press R to play again";
        case Phase::Lost:
            return "Out of lives - press R to play again";
    }
    return "";
}

std::string TowerPickMessage(const GameState& state) {
    const CardDef* card = state.data.FindCard(state.pending.cardId);
    if (!card || state.pending.effect < 0 ||
        state.pending.effect >= static_cast<int>(card->effects.size())) {
        return "Pick a tower";
    }

    const Effect& eff = card->effects[state.pending.effect];
    switch (eff.type) {
        case EffectType::LevelUp: {
            if (eff.target.empty() || eff.target == "any") {
                return "Pick a tower to level up";
            }
            const TowerDef* targetDef = state.data.FindTower(eff.target);
            const std::string targetName = targetDef ? targetDef->name : eff.target;
            return "Pick a " + targetName + " tower to level up";
        }
        case EffectType::Merge:
            if (state.pending.slots.empty()) {
                return "Pick the first tower to merge";
            }
            return "Pick a second matching tower to merge";
        case EffectType::ChangeTower: {
            const TowerDef* toDef = state.data.FindTower(eff.to);
            const std::string toName = toDef ? toDef->name : eff.to;
            if (toName.empty()) {
                return "Pick a tower to retrain";
            }
            return "Pick a tower to turn into " + toName;
        }
        default:
            return "Pick a tower";
    }
}

int FindClickedTowerSlot(const GameState& state, Vector2 mouse) {
    int bestSlot = -1;
    float bestDistSq = kTowerClickRadius * kTowerClickRadius;
    for (int i = 0; i < static_cast<int>(state.slots.size()); ++i) {
        const Vec2& pos = state.slots[i].pos;
        const float dx = mouse.x - pos.x;
        const float dy = mouse.y - pos.y;
        const float distSq = dx * dx + dy * dy;
        if (distSq <= bestDistSq) {
            bestDistSq = distSq;
            bestSlot = i;
        }
    }
    return bestSlot;
}

// ---- HUD & overlays ----

void DrawHud(const GameState& state) {
    DrawRectangle(0, 0, kWorldW, kBarHeight, Fade(BLACK, 0.72f));
    DrawLine(0, kBarHeight, kWorldW, kBarHeight, Fade(RAYWHITE, 0.25f));

    const int totalLevels = static_cast<int>(state.run.levels.size());
    const int shownLevel = (totalLevels > 0) ? std::min(state.levelIndex + 1, totalLevels) : 0;
    const int totalWaves = state.TotalWaves();
    const int shownWave = (totalWaves > 0) ? std::min(state.wave + 1, totalWaves) : 0;

    const char* text = TextFormat("Lvl %d/%d  Wave %d/%d  Lives %d  Coins %d",
                                  shownLevel, totalLevels, shownWave, totalWaves,
                                  state.lives, state.coins);
    const int textY = (kBarHeight - kHudFont) / 2;
    DrawText(text, kMargin, textY, kHudFont, RAYWHITE);
}

void DrawJokers(const GameState& state) {
    for (int i = 0; i < kMaxJokers; ++i) {
        const Rectangle rect = JokerSlotRect(i);
        const int x = static_cast<int>(rect.x);
        const int slotY = static_cast<int>(rect.y);
        const int slotW = static_cast<int>(rect.width);
        const int slotH = static_cast<int>(rect.height);
        const bool filled = i < static_cast<int>(state.jokers.size());

        const char* label = "Empty";
        Color fill = Fade(BLACK, 0.35f);
        Color border = Fade(LIGHTGRAY, 0.45f);
        Color textColor = Fade(LIGHTGRAY, 0.7f);

        if (filled) {
            const CardDef* card = state.data.FindCard(state.jokers[i].id);
            label = card ? card->name.c_str() : state.jokers[i].id.c_str();
            fill = Color{45, 52, 70, 235};
            border = GOLD;
            textColor = RAYWHITE;
        }

        DrawRectangle(x, slotY, slotW, slotH, fill);
        DrawRectangleLines(x, slotY, slotW, slotH, border);

        const int maxTextW = std::max(0, slotW - 4);
        const std::string shown = FitText(label, kSlotFont, maxTextW);
        const int textW = MeasureText(shown.c_str(), kSlotFont);
        const int textX = x + std::max(2, (slotW - textW) / 2);
        const int textY = slotY + (slotH - kSlotFont) / 2;
        DrawText(shown.c_str(), textX, textY, kSlotFont, textColor);
    }
}

void DrawStartButton(const GameState& state) {
    if (state.phase != Phase::Ready) {
        return;
    }

    const Rectangle btn = StartButtonRect();
    const bool hovered = CheckCollisionPointRec(WorldMouse(), btn);
    const Color fill = hovered ? Color{67, 160, 71, 245} : Color{46, 125, 50, 235};

    DrawRectangleRec(btn, fill);
    DrawRectangleLinesEx(btn, 2.0f, RAYWHITE);

    const char* label = "Start (Space)";
    const int textW = MeasureText(label, kButtonFont);
    const int textX = static_cast<int>(btn.x) + (static_cast<int>(btn.width) - textW) / 2;
    const int textY = static_cast<int>(btn.y) + (static_cast<int>(btn.height) - kButtonFont) / 2;
    DrawText(label, textX, textY, kButtonFont, RAYWHITE);
}

void DrawHint(const GameState& state) {
    const char* hint = PhaseHint(state);
    if (!hint || hint[0] == '\0') {
        return;
    }

    const int padX = kMargin;
    const int boxH = kBarHeight - kSlotGap;
    const int boxW = MeasureText(hint, kHintFont) + padX * 2;
    const int x = kMargin;
    const int y = kWorldH - boxH - kSlotGap;

    DrawRectangle(x, y, boxW, boxH, Fade(BLACK, 0.65f));
    DrawRectangleLines(x, y, boxW, boxH, Fade(RAYWHITE, 0.25f));
    DrawText(hint, x + padX, y + (boxH - kHintFont) / 2, kHintFont, RAYWHITE);
}

void DrawEndOverlay(const GameState& state) {
    if (state.phase != Phase::Won && state.phase != Phase::Lost) {
        return;
    }

    DrawRectangle(0, 0, kWorldW, kWorldH, Fade(BLACK, 0.72f));

    const int panelW = kWorldW / 3;
    const int panelH = kWorldH / 4;
    const int px = (kWorldW - panelW) / 2;
    const int py = (kWorldH - panelH) / 2;

    const bool won = (state.phase == Phase::Won);
    const char* title = won ? "You Won!" : "You Lost";
    const Color accent = won ? GOLD : Color{239, 83, 80, 255};

    DrawRectangle(px, py, panelW, panelH, Color{24, 28, 36, 240});
    DrawRectangleLines(px, py, panelW, panelH, accent);

    const int titleW = MeasureText(title, kTitleFont);
    DrawText(title, px + (panelW - titleW) / 2, py + panelH / 5, kTitleFont, accent);

    const char* prompt = "R: play again";
    const int promptW = MeasureText(prompt, kPromptFont);
    DrawText(prompt, px + (panelW - promptW) / 2, py + (panelH * 3) / 5, kPromptFont, RAYWHITE);
}

// ---- Card screen, tower picking & joker replacement ----

void DrawCardPanel(const Rectangle& rect, const std::string& header, const std::string& name,
                   const std::string& description, Color fill, Color border, Color titleColor) {
    const int x = static_cast<int>(rect.x);
    const int y = static_cast<int>(rect.y);
    const int w = static_cast<int>(rect.width);
    const int h = static_cast<int>(rect.height);
    const int pad = kMargin;
    const int innerW = std::max(0, w - pad * 2);

    DrawRectangle(x, y, w, h, fill);
    DrawRectangleLinesEx(rect, 2.0f, border);

    int cursorY = y + pad;
    if (!header.empty()) {
        const std::string fittedHeader = FitText(header, kSlotFont, innerW);
        DrawText(fittedHeader.c_str(), x + pad, cursorY, kSlotFont, Fade(LIGHTGRAY, 0.85f));
        cursorY += kSlotFont + kSlotGap;
    }

    const std::string fittedName = FitText(name, kCardTitleFont, innerW);
    DrawText(fittedName.c_str(), x + pad, cursorY, kCardTitleFont, titleColor);
    cursorY += kCardTitleFont + kSlotGap;

    DrawLine(x + pad, cursorY, x + w - pad, cursorY, Fade(RAYWHITE, 0.25f));
    cursorY += kSlotGap + 2;

    const int bodyH = std::max(0, (y + h - pad) - cursorY);
    DrawWrappedText(description, x + pad, cursorY, innerW, bodyH, kCardBodyFont, RAYWHITE);
}

void DrawCardOfferScreen(const GameState& state) {
    if (!IsOfferVisible(state)) {
        return;
    }

    DrawRectangle(0, kBarHeight, kWorldW, kWorldH - kBarHeight, Fade(BLACK, 0.62f));

    const bool isLevelReward = (state.phase == Phase::LevelReward);
    const char* heading = isLevelReward ? "Choose a Joker (Click or press 1-3)"
                                        : "Choose a Card (Click or press 1-3)";
    const int headingW = MeasureText(heading, kSectionFont);
    DrawText(heading, (kWorldW - headingW) / 2, kBarHeight + kMargin * 2, kSectionFont,
             isLevelReward ? GOLD : RAYWHITE);

    const int count = static_cast<int>(state.offered.size());
    for (int i = 0; i < count; ++i) {
        const std::string& id = state.offered[i];
        const CardDef* card = state.data.FindCard(id);
        const std::string name = card ? card->name : id;
        const std::string desc = card ? card->description : "";
        const std::string badge = TextFormat("[%d]", i + 1);

        const Color fill = isLevelReward ? Color{42, 40, 56, 245} : Color{28, 36, 48, 245};
        const Color border = isLevelReward ? GOLD : Color{120, 175, 225, 255};
        const Color titleColor = isLevelReward ? GOLD : RAYWHITE;

        DrawCardPanel(CardOfferRect(i, count), badge, name, desc, fill, border, titleColor);
    }
}

void DrawTowerPickPrompt(const GameState& state) {
    if (!state.pending.Active()) {
        return;
    }

    const std::string msg = TowerPickMessage(state);
    const int padX = kMargin * 2;
    const int boxH = kBarHeight;
    const int maxBoxW = kWorldW - kMargin * 4;
    const std::string shown = FitText(msg, kPromptFont, std::max(0, maxBoxW - padX * 2));
    const int boxW = MeasureText(shown.c_str(), kPromptFont) + padX * 2;
    const int x = (kWorldW - boxW) / 2;
    const int y = kBarHeight + kMargin;

    DrawRectangle(x, y, boxW, boxH, Color{24, 30, 42, 235});
    DrawRectangleLines(x, y, boxW, boxH, GOLD);
    DrawText(shown.c_str(), x + padX, y + (boxH - kPromptFont) / 2, kPromptFont, RAYWHITE);
}

void DrawJokerReplaceScreen(const GameState& state) {
    if (state.pendingJoker.empty()) {
        return;
    }

    DrawRectangle(0, kBarHeight, kWorldW, kWorldH - kBarHeight, Fade(BLACK, 0.72f));

    const char* heading = "Jokers Full - Click a Held Joker to Replace It";
    const int headingW = MeasureText(heading, kSectionFont);
    DrawText(heading, (kWorldW - headingW) / 2, kBarHeight + kMargin, kSectionFont, GOLD);

    const CardDef* waiting = state.data.FindCard(state.pendingJoker);
    const std::string waitName = waiting ? waiting->name : state.pendingJoker;
    const std::string waitDesc = waiting ? waiting->description : "";
    DrawCardPanel(WaitingJokerRect(), "Waiting Joker", waitName, waitDesc,
                  Color{50, 44, 32, 245}, GOLD, GOLD);

    const int heldCount = static_cast<int>(state.jokers.size());
    for (int i = 0; i < heldCount; ++i) {
        const std::string& id = state.jokers[i].id;
        const CardDef* held = state.data.FindCard(id);
        const std::string name = held ? held->name : id;
        const std::string desc = held ? held->description : "";
        const std::string badge = TextFormat("Replace #%d", i + 1);

        DrawCardPanel(HeldJokerReplaceRect(i, heldCount), badge, name, desc,
                      Color{34, 40, 56, 245}, LIGHTGRAY, RAYWHITE);
    }
}

// ---- Input handlers ----

void HandleStartInput(GameState& state) {
    if (IsKeyPressed(KEY_SPACE) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(WorldMouse(), StartButtonRect()))) {
        PressStart(state);
    }
}

void HandleOfferInput(GameState& state) {
    const int count = static_cast<int>(state.offered.size());
    const int keyLimit = std::min(count, 3);
    for (int i = 0; i < keyLimit; ++i) {
        if (IsKeyPressed(KEY_ONE + i) || IsKeyPressed(KEY_KP_1 + i)) {
            PickCard(state, i);
            return;
        }
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }
    const Vector2 mouse = WorldMouse();
    for (int i = 0; i < count; ++i) {
        if (CheckCollisionPointRec(mouse, CardOfferRect(i, count))) {
            PickCard(state, i);
            return;
        }
    }
}

void HandleTowerPickInput(GameState& state) {
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }
    const int slot = FindClickedTowerSlot(state, WorldMouse());
    if (slot >= 0) {
        ChooseTower(state, slot);
    }
}

void HandleJokerReplaceInput(GameState& state) {
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }
    const Vector2 mouse = WorldMouse();
    const int heldCount = static_cast<int>(state.jokers.size());
    for (int i = 0; i < heldCount; ++i) {
        if (CheckCollisionPointRec(mouse, HeldJokerReplaceRect(i, heldCount)) ||
            CheckCollisionPointRec(mouse, JokerSlotRect(i))) {
            ReplaceJoker(state, i);
            return;
        }
    }
}


// ---- Hover info, target highlights & joker info ----

void UpdateHoverSlot(const GameState& state, UiState& ui) {
    const int slot = FindClickedTowerSlot(state, WorldMouse());
    if (slot >= 0 && state.slots[slot].tower.has_value()) {
        ui.hoverSlot = slot;
    } else {
        ui.hoverSlot = -1;
    }
}

void DrawTargetHighlights(const GameState& state) {
    if (!state.pending.Active()) {
        return;
    }

    for (int i = 0; i < static_cast<int>(state.slots.size()); ++i) {
        const auto& slot = state.slots[i];
        const Vector2 center = {slot.pos.x, slot.pos.y};

        const bool alreadyChosen =
            std::find(state.pending.slots.begin(), state.pending.slots.end(), i) !=
            state.pending.slots.end();

        if (alreadyChosen) {
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                            kTowerClickRadius + 8.0f, GOLD);
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                            kTowerClickRadius + 10.0f, GOLD);
            DrawCircleV(center, kTowerClickRadius + 8.0f, Fade(GOLD, 0.22f));
        } else if (CanChooseTower(state, i)) {
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                            kTowerClickRadius + 6.0f, Color{100, 220, 255, 255});
            DrawCircleV(center, kTowerClickRadius + 6.0f, Fade(Color{100, 220, 255, 255}, 0.18f));
        }
    }
}

void DrawTowerHoverInfo(const GameState& state, const UiState& ui) {
    if (ui.hoverSlot < 0 || ui.hoverSlot >= static_cast<int>(state.slots.size())) {
        return;
    }
    const auto& slot = state.slots[ui.hoverSlot];
    if (!slot.tower.has_value()) {
        return;
    }

    const Tower& tower = *slot.tower;
    const std::string name = tower.def ? tower.def->name : "Tower";
    const TowerStats stats = EffectiveStats(state, tower);

    // Draw range circle around the hovered tower
    DrawCircleV({slot.pos.x, slot.pos.y}, stats.range, Fade(SKYBLUE, 0.10f));
    DrawCircleLines(static_cast<int>(slot.pos.x), static_cast<int>(slot.pos.y),
                    stats.range, Fade(SKYBLUE, 0.75f));

    // Build panel lines using EffectiveStats
    std::vector<std::string> lines;
    lines.push_back(TextFormat("%s  (Lv %d)", name.c_str(), tower.level));
    lines.push_back(TextFormat("Damage: %.1f", stats.damage));
    lines.push_back(TextFormat("Range: %.0f", stats.range));
    lines.push_back(TextFormat("Fire rate: %.2f/s", stats.fireRate));
    if (stats.splashRadius > 0.0f) {
        lines.push_back(TextFormat("Splash: %.0f", stats.splashRadius));
    }
    if (stats.slowFactor > 0.0f) {
        lines.push_back(TextFormat("Slow: %.0f%% (%.1fs)",
                                   stats.slowFactor * 100.0f, stats.slowDuration));
    }

    const int pad = kMargin;
    const int lineStep = kCardBodyFont + 4;
    int panelW = 160;
    for (const auto& line : lines) {
        panelW = std::max(panelW, MeasureText(line.c_str(), kCardBodyFont) + pad * 2);
    }
    const int panelH = static_cast<int>(lines.size()) * lineStep + pad * 2 - 4;

    // Position near tower, clamped inside world bounds
    float px = slot.pos.x + kTowerClickRadius + static_cast<float>(kMargin);
    float py = slot.pos.y - static_cast<float>(panelH) * 0.5f;
    if (px + panelW > kWorldW - kMargin) {
        px = slot.pos.x - kTowerClickRadius - static_cast<float>(kMargin) - panelW;
    }
    px = std::clamp(px, static_cast<float>(kMargin), static_cast<float>(kWorldW - panelW - kMargin));
    py = std::clamp(py, static_cast<float>(kBarHeight + kMargin),
                    static_cast<float>(kWorldH - panelH - kMargin));

    const int ix = static_cast<int>(px);
    const int iy = static_cast<int>(py);
    DrawRectangle(ix, iy, panelW, panelH, Color{20, 24, 34, 238});
    DrawRectangleLines(ix, iy, panelW, panelH, SKYBLUE);

    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        const Color color = (i == 0) ? GOLD : RAYWHITE;
        DrawText(lines[i].c_str(), ix + pad, iy + pad + i * lineStep, kCardBodyFont, color);
    }
}

void DrawJokerHoverInfo(const GameState& state) {
    const Vector2 mouse = WorldMouse();
    const int heldCount = static_cast<int>(state.jokers.size());
    int hoveredIndex = -1;
    for (int i = 0; i < heldCount; ++i) {
        if (CheckCollisionPointRec(mouse, JokerSlotRect(i))) {
            hoveredIndex = i;
            break;
        }
    }
    if (hoveredIndex < 0) {
        return;
    }

    const std::string& id = state.jokers[hoveredIndex].id;
    const CardDef* card = state.data.FindCard(id);
    const std::string name = card ? card->name : id;
    const std::string desc = card ? card->description : "";

    const Rectangle slotRect = JokerSlotRect(hoveredIndex);
    const int panelW = 240;
    const int pad = kMargin;
    const int innerW = panelW - pad * 2;
    const auto descLines = WrapText(desc, kCardBodyFont, innerW, 6);
    const int lineStep = kCardBodyFont + 4;
    const int panelH = pad * 2 + kCardTitleFont + kSlotGap + 6 +
                       static_cast<int>(descLines.size()) * lineStep;

    float px = slotRect.x + (slotRect.width - panelW) * 0.5f;
    float py = slotRect.y + slotRect.height + static_cast<float>(kSlotGap);
    px = std::clamp(px, static_cast<float>(kMargin), static_cast<float>(kWorldW - panelW - kMargin));
    py = std::clamp(py, static_cast<float>(kBarHeight + 2),
                    static_cast<float>(kWorldH - panelH - kMargin));

    DrawCardPanel({px, py, static_cast<float>(panelW), static_cast<float>(panelH)},
                  "", name, desc, Color{32, 34, 48, 245}, GOLD, GOLD);
}

} // namespace

void HandleInput(GameState& state, UiState& ui) {
    UpdateHoverSlot(state, ui);

    if (state.phase == Phase::Ready) {
        HandleStartInput(state);
    } else if (!state.pendingJoker.empty()) {
        HandleJokerReplaceInput(state);
    } else if (state.pending.Active()) {
        HandleTowerPickInput(state);
    } else if (IsOfferVisible(state)) {
        HandleOfferInput(state);
    }
}

void DrawUi(const GameState& state, const UiState& ui) {
    DrawTargetHighlights(state);
    DrawTowerHoverInfo(state, ui);
    DrawHud(state);
    DrawJokers(state);
    DrawStartButton(state);
    DrawCardOfferScreen(state);
    DrawTowerPickPrompt(state);
    DrawJokerReplaceScreen(state);
    DrawJokerHoverInfo(state);
    DrawHint(state);
    DrawEndOverlay(state);
}