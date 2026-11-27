// SPDX-License-Identifier: MIT
// From ch1-k-mc/JustEnoughItems-Bedrock (include/jei/JeiApi.h), the C API of Just Enough Items for Bedrock.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include <Windows.h>

extern "C" {
typedef struct jei_group_callbacks {
    int (*count)(void* user);
    bool (*getEntry)(void* user, int index, char* buf, int bufSize);
    void (*onClick)(void* user, int index, int button);
    void (*onRemove)(void* user, int index);
} jei_group_callbacks;

typedef int (*jei_api_version_t)();
typedef bool (*jei_register_bookmark_group_t)(char const* id, char const* title, jei_group_callbacks const* cb, void* user);
typedef bool (*jei_unregister_bookmark_group_t)(char const* id);
typedef bool (*jei_notify_bookmark_group_changed_t)(char const* id);
typedef bool (*jei_get_bookmark_area_t)(int* x, int* y, int* width, int* height);
typedef bool (*jei_reserve_left_top_t)(char const* id, int bottom);

typedef int (*jei_recipe_api_version_t)();
typedef bool (*jei_register_recipe_category_t)(char const* json);
typedef bool (*jei_remove_recipe_category_t)(char const* uid);
typedef bool (*jei_add_recipes_t)(char const* categoryUid, char const* json);
typedef bool (*jei_add_recipe_catalyst_t)(char const* categoryUid, char const* item);
typedef bool (*jei_add_ingredient_info_t)(char const* itemsJson, char const* descriptionJson);
typedef bool (*jei_add_recipe_click_area_t)(char const* screen, int x, int y, int width, int height, char const* categoryUid);
typedef char const* (*jei_last_error_t)();

typedef struct jei_draw_api {
    void* handle;
    void* uiRenderContext;
    void* clientInstance;
    int   originX, originY;
    void (*fill)(void* handle, int x0, int y0, int x1, int y1, unsigned int argb);
    void (*text)(void* handle, char const* utf8, int x, int y, unsigned int argb, bool shadow);
    int (*textWidth)(void* handle, char const* utf8);
    void (*item)(void* handle, char const* item, int x, int y, float scale);
    bool (*image)(void* handle, char const* texture, int x, int y, int w, int h, float u0, float v0, float u1, float v1);
    void (*clip)(void* handle, int x0, int y0, int x1, int y1);
} jei_draw_api;
typedef struct jei_category_callbacks {
    void (*draw)(void* user, char const* recipeId, char const* data, jei_draw_api const* api, int mouseX, int mouseY);
    bool (*tooltip)(void* user, char const* recipeId, char const* data, int mouseX, int mouseY, char* buf, int bufSize);
} jei_category_callbacks;
typedef bool (*jei_set_category_callbacks_t)(char const* categoryUid, jei_category_callbacks const* cb, void* user);
typedef bool (*jei_set_category_hidden_t)(char const* categoryUid, bool hidden);
}

namespace jei {

class Api {
public:
    struct Group {
        std::function<int()>                 count;
        std::function<std::string(int index)> entry;
        std::function<void(int index, int button)> onClick;
        std::function<void(int index)>             onRemove;
    };

    static Api& get() {
        static Api instance;
        return instance;
    }

    bool available() {
        resolve();
        return mVersion != nullptr && mVersion() == 1;
    }

    bool registerGroup(std::string const& id, std::string const& title, Group group) {
        if (!available() || !mRegister) return false;
        auto* slot = new Group(std::move(group));
        jei_group_callbacks cb{&Api::countTrampoline, &Api::entryTrampoline, &Api::clickTrampoline, &Api::removeTrampoline};
        if (!mRegister(id.c_str(), title.c_str(), &cb, slot)) {
            delete slot;
            return false;
        }
        forget(id);
        mSlots.push_back({id, slot});
        return true;
    }

    bool unregisterGroup(std::string const& id) {
        bool ok = available() && mUnregister && mUnregister(id.c_str());
        forget(id);
        return ok;
    }

    bool notifyChanged(std::string const& id) { return available() && mNotify && mNotify(id.c_str()); }

    bool reserveLeftTop(std::string const& id, int bottom) { return available() && mReserveLeftTop && mReserveLeftTop(id.c_str(), bottom); }

    bool recipesAvailable() {
        resolve();
        return mRecipeVersion != nullptr && mRecipeVersion() == 1;
    }
    bool registerRecipeCategory(std::string const& json) { return recipesAvailable() && mRegisterCategory && mRegisterCategory(json.c_str()); }
    bool removeRecipeCategory(std::string const& uid) { return recipesAvailable() && mRemoveCategory && mRemoveCategory(uid.c_str()); }
    bool addRecipes(std::string const& categoryUid, std::string const& json) {
        return recipesAvailable() && mAddRecipes && mAddRecipes(categoryUid.c_str(), json.c_str());
    }
    bool addRecipeCatalyst(std::string const& categoryUid, std::string const& item) {
        return recipesAvailable() && mAddCatalyst && mAddCatalyst(categoryUid.c_str(), item.c_str());
    }
    bool addIngredientInfo(std::string const& itemsJson, std::string const& descriptionJson) {
        return recipesAvailable() && mAddInfo && mAddInfo(itemsJson.c_str(), descriptionJson.c_str());
    }
    bool setCategoryCallbacks(std::string const& categoryUid, jei_category_callbacks const* cb, void* user) {
        return recipesAvailable() && mSetCallbacks && mSetCallbacks(categoryUid.c_str(), cb, user);
    }
    bool setCategoryHidden(std::string const& categoryUid, bool hidden) {
        return recipesAvailable() && mSetHidden && mSetHidden(categoryUid.c_str(), hidden);
    }
    bool addRecipeClickArea(std::string const& screen, int x, int y, int width, int height, std::string const& categoryUid) {
        return recipesAvailable() && mAddClickArea && mAddClickArea(screen.c_str(), x, y, width, height, categoryUid.c_str());
    }
    std::string lastError() { return (available() && mLastError) ? std::string(mLastError()) : std::string(); }

    bool getBookmarkArea(int& x, int& y, int& width, int& height) {
        return available() && mArea && mArea(&x, &y, &width, &height);
    }

private:
    struct SlotRef {
        std::string id;
        Group*      group;
    };

    void resolve() {
        if (mVersion && mRecipeVersion) return;
        HMODULE dll = ::GetModuleHandleW(L"JustEnoughItems.dll");
        if (!dll) return;
        mVersion    = reinterpret_cast<jei_api_version_t>(::GetProcAddress(dll, "jei_api_version"));
        mRegister   = reinterpret_cast<jei_register_bookmark_group_t>(::GetProcAddress(dll, "jei_register_bookmark_group"));
        mUnregister = reinterpret_cast<jei_unregister_bookmark_group_t>(::GetProcAddress(dll, "jei_unregister_bookmark_group"));
        mNotify     = reinterpret_cast<jei_notify_bookmark_group_changed_t>(::GetProcAddress(dll, "jei_notify_bookmark_group_changed"));
        mArea       = reinterpret_cast<jei_get_bookmark_area_t>(::GetProcAddress(dll, "jei_get_bookmark_area"));
        mReserveLeftTop = reinterpret_cast<jei_reserve_left_top_t>(::GetProcAddress(dll, "jei_reserve_left_top"));
        mRecipeVersion    = reinterpret_cast<jei_recipe_api_version_t>(::GetProcAddress(dll, "jei_recipe_api_version"));
        mRegisterCategory = reinterpret_cast<jei_register_recipe_category_t>(::GetProcAddress(dll, "jei_register_recipe_category"));
        mRemoveCategory   = reinterpret_cast<jei_remove_recipe_category_t>(::GetProcAddress(dll, "jei_remove_recipe_category"));
        mAddRecipes       = reinterpret_cast<jei_add_recipes_t>(::GetProcAddress(dll, "jei_add_recipes"));
        mAddCatalyst      = reinterpret_cast<jei_add_recipe_catalyst_t>(::GetProcAddress(dll, "jei_add_recipe_catalyst"));
        mLastError        = reinterpret_cast<jei_last_error_t>(::GetProcAddress(dll, "jei_last_error"));
        mAddInfo          = reinterpret_cast<jei_add_ingredient_info_t>(::GetProcAddress(dll, "jei_add_ingredient_info"));
        mAddClickArea     = reinterpret_cast<jei_add_recipe_click_area_t>(::GetProcAddress(dll, "jei_add_recipe_click_area"));
        mSetCallbacks     = reinterpret_cast<jei_set_category_callbacks_t>(::GetProcAddress(dll, "jei_set_category_callbacks"));
        mSetHidden        = reinterpret_cast<jei_set_category_hidden_t>(::GetProcAddress(dll, "jei_set_category_hidden"));
    }

    void forget(std::string const& id) {
        for (auto it = mSlots.begin(); it != mSlots.end(); ++it) {
            if (it->id == id) {
                delete it->group;
                mSlots.erase(it);
                return;
            }
        }
    }

    static int countTrampoline(void* user) {
        auto* g = static_cast<Group*>(user);
        return g->count ? g->count() : 0;
    }
    static bool entryTrampoline(void* user, int index, char* buf, int bufSize) {
        auto* g = static_cast<Group*>(user);
        if (!g->entry || bufSize <= 0) return false;
        std::string json = g->entry(index);
        if (json.empty() || static_cast<int>(json.size()) + 1 > bufSize) return false;
        json.copy(buf, json.size());
        buf[json.size()] = '\0';
        return true;
    }
    static void clickTrampoline(void* user, int index, int button) {
        auto* g = static_cast<Group*>(user);
        if (g->onClick) g->onClick(index, button);
    }
    static void removeTrampoline(void* user, int index) {
        auto* g = static_cast<Group*>(user);
        if (g->onRemove) g->onRemove(index);
    }

    jei_api_version_t                   mVersion    = nullptr;
    jei_register_bookmark_group_t       mRegister   = nullptr;
    jei_unregister_bookmark_group_t     mUnregister = nullptr;
    jei_notify_bookmark_group_changed_t mNotify     = nullptr;
    jei_get_bookmark_area_t             mArea       = nullptr;
    jei_reserve_left_top_t              mReserveLeftTop = nullptr;
    jei_recipe_api_version_t            mRecipeVersion    = nullptr;
    jei_register_recipe_category_t      mRegisterCategory = nullptr;
    jei_remove_recipe_category_t        mRemoveCategory   = nullptr;
    jei_add_recipes_t                   mAddRecipes       = nullptr;
    jei_add_recipe_catalyst_t           mAddCatalyst      = nullptr;
    jei_last_error_t                    mLastError        = nullptr;
    jei_add_ingredient_info_t           mAddInfo          = nullptr;
    jei_add_recipe_click_area_t         mAddClickArea     = nullptr;
    jei_set_category_callbacks_t        mSetCallbacks     = nullptr;
    jei_set_category_hidden_t           mSetHidden        = nullptr;
    std::vector<SlotRef>                mSlots;
};

}
