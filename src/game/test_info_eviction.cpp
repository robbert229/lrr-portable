// SPDX-License-Identifier: LGPL-3.0-or-later
/* test_info_eviction — queuing a tenth instance of a message evicts the
 * oldest and releases it with its text (#1028). free is wrapped to see
 * which blocks the unit releases. */
#include "game/info_unit.h"
#include "test/lrr_test.h"

#include <cstdlib>
#include <cstring>
#include <vector>

static std::vector<void*> freed;

extern "C" void __real_free(void* block);
extern "C" void __wrap_free(void* block)
{
    freed.push_back(block);
    __real_free(block);
}

static bool was_freed(const void* block)
{
    for (void* f : freed)
        if (f == block) return true;
    return false;
}

int main(void)
{
    info_initialise(nullptr);
    constexpr unsigned int message = 0;
    InfoMessageInstance* instances[10];
    for (auto*& instance : instances) {
        instance = static_cast<InfoMessageInstance*>(std::calloc(1, sizeof(*instance)));
        instance->text = static_cast<char*>(std::malloc(8));
        std::strcpy(instance->text, "message");
    }
    char* evictedText = instances[0]->text;
    for (auto* instance : instances)
        info_message_add_instance(message, instance);

    CHECK(was_freed(instances[0]), "the evicted instance is released");
    CHECK(was_freed(evictedText), "the evicted instance's text is released");
    for (int i = 1; i < 10; ++i) {
        CHECK(!was_freed(instances[i]), "a queued instance is kept");
        CHECK(!was_freed(instances[i]->text), "a queued instance keeps its text");
    }
    CHECK_EQ(info_message_get_instance(message, 0), instances[1]);
    CHECK_EQ(info_message_get_instance(message, 8), instances[9]);

    while (InfoMessageInstance* instance = info_message_remove_instance(message, 0)) {
        std::free(instance->text);
        std::free(instance);
    }
    return lrr_test_result("info_eviction");
}
