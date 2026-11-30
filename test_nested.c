/*
** Minimal headless reproduction of nested container clipping/hit-test bug.
** Flow: shop;bag-scroll;click-edge;close-bag;shop-draw
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MU_REAL float
#define MU_REAL_FMT "%.3g"
#define MU_SLIDER_FMT "%.2f"
#define MU_MAX_FMT 127
#define MU_COMMANDLIST_SIZE (256 * 1024)
#define MU_ROOTLIST_SIZE 32
#define MU_CONTAINERSTACK_SIZE 32
#define MU_CLIPSTACK_SIZE 32
#define MU_IDSTACK_SIZE 32
#define MU_LAYOUTSTACK_SIZE 16
#define MU_CONTAINERPOOL_SIZE 48
#define MU_TREENODEPOOL_SIZE 48
#define MU_MAX_WIDTHS 16

#define mu_stack(T, n) struct { int idx; T items[n]; }
#define mu_min(a, b) ((a) < (b) ? (a) : (b))
#define mu_max(a, b) ((a) > (b) ? (a) : (b))
#define mu_clamp(x, a, b) mu_min(b, mu_max(a, x))

#include "src/microui.h"

/* override source to get static functions */
#define static
#include "src/microui.c"
#undef static

static int g_text_width(mu_Font font, const char *str, int len) {
  if (len < 0) len = strlen(str);
  return len * 8;
}

static int g_text_height(mu_Font font) {
  return 18;
}

static void dump_clip_stack(mu_Context *ctx, const char *label) {
  printf("  [%s] clip_stack(idx=%d): ", label, ctx->clip_stack.idx);
  for (int i = 0; i < ctx->clip_stack.idx; i++) {
    mu_Rect r = ctx->clip_stack.items[i];
    printf("[%d,%d %dx%d] ", r.x, r.y, r.w, r.h);
  }
  printf("\n");
}

static void dump_container_stack(mu_Context *ctx, const char *label) {
  printf("  [%s] container_stack(idx=%d): ", label, ctx->container_stack.idx);
  for (int i = 0; i < ctx->container_stack.idx; i++) {
    mu_Container *c = ctx->container_stack.items[i];
    printf("%p(head=%p,open=%d) ", (void*)c, (void*)c->head, c->open);
  }
  printf(" hover_root=%p next_hover=%p\n", (void*)ctx->hover_root, (void*)ctx->next_hover_root);
}

int main(void) {
  mu_Context *ctx = calloc(1, sizeof(mu_Context));
  mu_init(ctx);
  ctx->text_width = g_text_width;
  ctx->text_height = g_text_height;

  /* --- Frame 1: Open shop and bag, populate bag with scroll list --- */
  printf("=== Frame 1: Open shop + bag with scroll list ===\n");
  mu_begin(ctx);
  mu_input_mousemove(ctx, 200, 200);

  /* Shop window */
  if (mu_begin_window(ctx, "Shop", mu_rect(50, 50, 300, 400))) {
    dump_clip_stack(ctx, "shop-begin");
    dump_container_stack(ctx, "shop-begin");

    mu_layout_row(ctx, 1, (int[]){-1}, 30);
    mu_button(ctx, "Shop Item 1");
    mu_button(ctx, "Shop Item 2");
    mu_button(ctx, "Shop Item 3");
    mu_button(ctx, "Shop Item 4");

    dump_clip_stack(ctx, "shop-draw-done");

    /* Bag window (nested in same frame) */
    if (mu_begin_window(ctx, "Bag", mu_rect(100, 80, 200, 300))) {
      dump_clip_stack(ctx, "bag-begin");
      dump_container_stack(ctx, "bag-begin");

      mu_layout_row(ctx, 1, (int[]){-1}, 0);
      mu_label(ctx, "Bag Contents:");

      /* Scroll panel inside bag */
      mu_layout_row(ctx, 1, (int[]){-1}, -100);
      mu_begin_panel(ctx, "BagScrollList");
      dump_clip_stack(ctx, "panel-begin");
      dump_container_stack(ctx, "panel-begin");

      mu_Container *panel = mu_get_current_container(ctx);
      printf("  panel->body: [%d,%d %dx%d]\n",
             panel->body.x, panel->body.y, panel->body.w, panel->body.h);
      printf("  panel->rect: [%d,%d %dx%d]\n",
             panel->rect.x, panel->rect.y, panel->rect.w, panel->rect.h);

      mu_layout_row(ctx, 1, (int[]){-1}, 25);
      for (int i = 0; i < 20; i++) {
        char buf[32];
        sprintf(buf, "Bag Item %d", i + 1);
        mu_button(ctx, buf);
      }

      mu_end_panel(ctx);
      dump_clip_stack(ctx, "panel-end");
      dump_container_stack(ctx, "panel-end");

      mu_end_window(ctx);
      dump_clip_stack(ctx, "bag-end");
      dump_container_stack(ctx, "bag-end");
    }
    mu_end_window(ctx);
    dump_clip_stack(ctx, "shop-end");
  }
  mu_end(ctx);
  printf("  mu_end: clip_stack.idx=%d (expect 0)\n\n", ctx->clip_stack.idx);

  /* --- Frame 2: Click on bag scrollbar edge (simulate click-edge) --- */
  printf("=== Frame 2: Click near bag scroll list border ===\n");
  mu_begin(ctx);
  /* Mouse at the right edge of the bag panel — the scrollbar area */
  mu_input_mousemove(ctx, 282, 250);
  mu_input_mousedown(ctx, 282, 250, MU_MOUSE_LEFT);

  if (mu_begin_window(ctx, "Shop", mu_rect(50, 50, 300, 400))) {
    mu_layout_row(ctx, 1, (int[]){-1}, 30);
    mu_button(ctx, "Shop Item 1");
    int clicked = mu_button(ctx, "Shop Item 2");
    printf("  Shop button 2 clicked: %d (should be 0)\n", clicked);
    mu_button(ctx, "Shop Item 3");

    if (mu_begin_window(ctx, "Bag", mu_rect(100, 80, 200, 300))) {
      mu_layout_row(ctx, 1, (int[]){-1}, 0);
      mu_label(ctx, "Bag Contents:");

      mu_layout_row(ctx, 1, (int[]){-1}, -100);
      mu_begin_panel(ctx, "BagScrollList");

      mu_layout_row(ctx, 1, (int[]){-1}, 25);
      for (int i = 0; i < 20; i++) {
        char buf[32];
        sprintf(buf, "Bag Item %d", i + 1);
        mu_button(ctx, buf);
      }

      mu_end_panel(ctx);
      mu_end_window(ctx);
    }
    mu_end_window(ctx);
  }
  mu_input_mouseup(ctx, 282, 250, MU_MOUSE_LEFT);
  mu_end(ctx);
  printf("  mu_end: clip_stack.idx=%d (expect 0)\n\n", ctx->clip_stack.idx);

  /* --- Frame 3: Close bag --- */
  printf("=== Frame 3: Close bag (click close button) ===\n");
  mu_begin(ctx);
  mu_input_mousemove(ctx, 282, 82);
  mu_input_mousedown(ctx, 282, 82, MU_MOUSE_LEFT);

  if (mu_begin_window(ctx, "Shop", mu_rect(50, 50, 300, 400))) {
    mu_layout_row(ctx, 1, (int[]){-1}, 30);
    mu_button(ctx, "Shop Item 1");
    mu_button(ctx, "Shop Item 2");

    if (mu_begin_window(ctx, "Bag", mu_rect(100, 80, 200, 300))) {
      mu_layout_row(ctx, 1, (int[]){-1}, -100);
      mu_begin_panel(ctx, "BagScrollList");
      mu_layout_row(ctx, 1, (int[]){-1}, 25);
      for (int i = 0; i < 20; i++) {
        char buf[32];
        sprintf(buf, "Bag Item %d", i + 1);
        mu_button(ctx, buf);
      }
      mu_end_panel(ctx);
      mu_end_window(ctx);
    }
    mu_end_window(ctx);
  }
  mu_input_mouseup(ctx, 282, 82, MU_MOUSE_LEFT);
  mu_end(ctx);
  printf("  mu_end: clip_stack.idx=%d (expect 0)\n", ctx->clip_stack.idx);
  printf("  Bag open=%d\n", mu_get_container(ctx, "Bag")->open);

  /* --- Frame 4: Shop drawing after bag closed --- */
  printf("\n=== Frame 4: Shop after bag closed (check drawing/clip) ===\n");
  mu_begin(ctx);
  mu_input_mousemove(ctx, 150, 200);

  if (mu_begin_window(ctx, "Shop", mu_rect(50, 50, 300, 400))) {
    dump_clip_stack(ctx, "shop-after-bag-close");
    mu_layout_row(ctx, 1, (int[]){-1}, 30);
    mu_button(ctx, "Shop Item 1");
    mu_button(ctx, "Shop Item 2");
    mu_button(ctx, "Shop Item 3");
    mu_end_window(ctx);
  }
  mu_end(ctx);
  printf("  mu_end: clip_stack.idx=%d (expect 0)\n", ctx->clip_stack.idx);

  /* Dump command list to analyze CLIP commands */
  printf("\n=== Command list analysis (Frame 4) ===\n");
  mu_Command *cmd = NULL;
  int cmd_idx = 0;
  while (mu_next_command(ctx, &cmd)) {
    switch (cmd->type) {
      case MU_COMMAND_JUMP:
        printf("  %d: JUMP -> %p\n", cmd_idx, (void*)cmd->jump.dst);
        break;
      case MU_COMMAND_CLIP:
        printf("  %d: CLIP [%d,%d %dx%d]\n", cmd_idx,
               cmd->clip.rect.x, cmd->clip.rect.y,
               cmd->clip.rect.w, cmd->clip.rect.h);
        break;
      case MU_COMMAND_RECT:
        printf("  %d: RECT [%d,%d %dx%d]\n", cmd_idx,
               cmd->rect.rect.x, cmd->rect.rect.y,
               cmd->rect.rect.w, cmd->rect.rect.h);
        break;
      default:
        printf("  %d: type=%d\n", cmd_idx, cmd->type);
        break;
    }
    cmd_idx++;
  }

  free(ctx);
  printf("\nDone.\n");
  return 0;
}
