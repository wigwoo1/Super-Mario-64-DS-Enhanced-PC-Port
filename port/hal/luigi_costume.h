#pragma once

struct Player;
struct Model;

// Native presentation hooks. The player retains all of its normal models,
// animations and state; a compatible costume is used only for drawing.
void pc_luigi_costume_update(Player *player);
void pc_luigi_costume_cleanup(Player *player);
Model *pc_luigi_costume_model(Player *player, Model *body);
