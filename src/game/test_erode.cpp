// SPDX-License-Identifier: LGPL-3.0-or-later
/* test_erode — erosion time from a cell's resistance, cardinal selection
 * around a lava source, and suppression until a neighbor's lock expires. */
#include "game/erode_link_names.h"
#include "game/erode.h"
#include "game/lego_globs.h"
#include "game/lego_level_record.h"
#include "test/lrr_test.h"

int main(void)
{
    Lego_Block blocks[9] = {};
    Lego_Level level = {};
    level.width = 3;
    level.height = 3;
    level.blocks = blocks;
    legoGlobs.currLevel = &level;
    erode_initialise(10.0f, 1.0f, 1.0f);
    unsigned int slot = 99;
    CHECK_EQ(erode_get_free_activity(&slot), 1);
    CHECK_EQ(slot, 0u);

    ErodePoint2I center = { 1, 1 }, north = { 1, 0 }, adjacent = {};
    blocks[1].flags1 = 0x8u; // Floor.
    blocks[1].f_06 = 4;
    blocks[5].flags1 = 0x8u;
    blocks[5].f_06 = 2;
    CHECK_EQ(erode_get_block_erode_rate(&north), 250.0f);
    CHECK_EQ(erode_find_adjacent_block(&center, &adjacent), 0);
    blocks[4].f_02 = 6; // Lava.
    CHECK_EQ(erode_find_adjacent_block(&center, &adjacent), 1);
    CHECK_EQ(adjacent.x, 1);
    CHECK_EQ(adjacent.y, 0);

    erode_add_locked_block(&north);
    CHECK_EQ(erode_is_block_locked(&north), 1);
    CHECK_EQ(erode_find_adjacent_block(&center, &adjacent), 1);
    CHECK_EQ(adjacent.x, 2);
    CHECK_EQ(adjacent.y, 1);
    erode_update(25.0f);
    CHECK_EQ(erode_is_block_locked(&north), 1);
    erode_update(1.0f);
    CHECK_EQ(erode_is_block_locked(&north), 0);
    CHECK_EQ(erode_find_adjacent_block(&center, &adjacent), 1);
    CHECK_EQ(adjacent.x, 1);
    CHECK_EQ(adjacent.y, 0);

    // A lava source on the grid's edge (#1009): the neighbours past the
    // edge are skipped, not read from the row before the grid or, past the
    // last column, from the start of the next row. Eligible floor blocks
    // sit in both places so that reading them would be seen.
    Lego_Block guarded[3 + 9] = {};
    Lego_Block* edge = guarded + 3; // guarded[0..2] is row -1.
    for (Lego_Block& block : guarded) {
        block.flags1 = 0x8u; // Floor.
        block.f_06 = 1;
    }
    level.blocks = edge;
    ErodePoint2I corner = { 0, 0 };
    edge[0].f_02 = 6; // Lava at (0, 0), its in-grid neighbours ineligible.
    edge[1].flags1 = 0;
    edge[3].flags1 = 0;
    CHECK_EQ(erode_find_adjacent_block(&corner, &adjacent), 0);
    ErodePoint2I eastEdge = { 2, 0 };
    edge[0].f_02 = 0;
    edge[2].f_02 = 6; // Lava at (2, 0); (3, 0) would be (0, 1).
    edge[1].flags1 = 0;
    edge[5].flags1 = 0;
    edge[3].flags1 = 0x8u;
    CHECK_EQ(erode_find_adjacent_block(&eastEdge, &adjacent), 0);
    level.blocks = blocks;
    legoGlobs.currLevel = nullptr;
    return lrr_test_result("erode");
}
