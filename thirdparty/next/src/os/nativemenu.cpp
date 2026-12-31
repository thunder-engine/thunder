/*
    This file is part of Thunder Next.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <os/nativemenu.h>
#include <os/menubar.h>

#include <utility>

/*!
    \class NativeMenu
    \brief The NativeMenu class provides a native menu.
    \since Next 1.0
    \inmodule OS

    NativeMenu represents a menu in a native menu bar. It supports
    actions, submenus, separators, and keyboard shortcuts.

    \sa NativeMenuBar
 */
/*!
    Constructs a native menu with the specified \a title.
 */
NativeMenu::NativeMenu(const TString &title) :
        m_title(title),
        m_menuBar(nullptr) {
}

/*!
    Destroys the native menu and all its submenus.
 */
NativeMenu::~NativeMenu() {
    // Delete all submenus to prevent memory leaks.
    for(NativeMenu *menu : m_menus) {
        delete menu;
    }
    m_menus.clear();
}

/*!
    Returns the menu title.
 */
TString NativeMenu::title() const {
    return m_title;
}

/*!
    Sets the menu \a title.
 */
void NativeMenu::setTitle(const TString &title) {
    if(m_title != title) {
        m_title = title;
        notifyChanged();
    }
}

/*!
    Adds an action with the specified \a text and \a handler.
    Returns a pointer to the added action item.
 */
NativeMenu::Item *NativeMenu::addAction(const TString &text, const std::function<void()> &handler,
                                        bool checkable, bool checked,
                                        int shortcut, int shortcutModifiers) {
    Item item;
    item.text = text;
    item.triggered = handler;
    item.checkable = checkable;
    item.checked = checkable && checked;
    item.shortcut = shortcut;
    item.shortcutModifiers = shortcutModifiers;
    m_items.push_back(std::move(item));
    notifyChanged();
    return &m_items.back();
}

/*!
    Sets the text of the action at the specified \a index.
 */
void NativeMenu::setActionText(size_t index, const TString &text) {
    if(index >= m_items.size()) {
        return;
    }
    Item &item = m_items[index];
    if(item.separator || item.submenu || item.text == text) {
        return;
    }
    item.text = text;
    notifyChanged();
}

/*!
    Sets the enabled state of the action at the specified \a index.
 */
void NativeMenu::setActionEnabled(size_t index, bool enabled) {
    if(index >= m_items.size()) {
        return;
    }
    Item &item = m_items[index];
    if(item.separator || item.submenu || item.enabled == enabled) {
        return;
    }
    item.enabled = enabled;
    notifyChanged();
}

/*!
    Sets the checked state of the action at the specified \a index.
 */
void NativeMenu::setActionChecked(size_t index, bool checked) {
    if(index >= m_items.size()) {
        return;
    }
    Item &item = m_items[index];
    if(item.separator || item.submenu || !item.checkable || item.checked == checked) {
        return;
    }
    item.checked = checked;
    notifyChanged();
}

/*!
    Adds a submenu with the specified \a title.
    Returns a pointer to the added submenu.
 */
NativeMenu *NativeMenu::addMenu(const TString &title) {
    NativeMenu *menu = new NativeMenu(title);
    menu->setMenuBar(m_menuBar);
    Item item;
    item.text = title;
    item.submenu = menu;
    m_items.push_back(std::move(item));
    m_menus.push_back(menu);
    notifyChanged();
    return menu;
}

/*!
    Adds a separator to the menu.
 */
void NativeMenu::addSeparator() {
    Item item;
    item.separator = true;
    m_items.push_back(std::move(item));
    notifyChanged();
}

/*!
    Returns the list of menu items.
 */
const std::deque<NativeMenu::Item> &NativeMenu::items() const {
    return m_items;
}

/*!
    Clears all menu items and submenus.
 */
void NativeMenu::clear() {
    // Delete all submenus to prevent memory leaks.
    for(NativeMenu *menu : m_menus) {
        delete menu;
    }
    m_menus.clear();
    m_items.clear();
    notifyChanged();
}

/*!
    Triggers the action at the specified \a index.
 */
void NativeMenu::triggerAction(size_t index) {
    if(index >= m_items.size()) {
        return;
    }
    Item &item = m_items[index];
    if(item.separator || item.submenu || !item.enabled) {
        return;
    }
    if(item.checkable) {
        item.checked = !item.checked;
        notifyChanged();
    }
    if(item.triggered) {
        item.triggered();
    }
}

void NativeMenu::setMenuBar(NativeMenuBar *bar) {
    m_menuBar = bar;
    for(const auto &menu : m_menus) {
        menu->setMenuBar(bar);
    }
}

void NativeMenu::notifyChanged() {
    if(m_menuBar) {
        m_menuBar->rebuild();
    }
}
