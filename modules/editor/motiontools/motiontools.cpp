#include "motiontools.h"

#include <engine.h>
#include <widget.h>
#include <editor/propertyedit.h>

#include <cstring>

#include "converter/animationbuilder.h"

#include "editor/gadget/animationedit.h"
#include "editor/editor/animationcontrolleredit.h"
#include "editor/property/conditionpropertyeditor.h"

static const char *meta = \
"{"
"   \"module\": \"MotionTools\","
"   \"version\": \"2.0\","
"   \"description\": \"Animation Tools plugin\","
"   \"author\": \"Evgeniy Prikazchikov\","
"   \"objects\": {"
"       \"AnimationBuilderSettings\": \"converter\","
"       \"AnimationEdit\": \"gadget\","
"       \"AnimationControllerEdit\": \"editor\""
"   }"
"}";

Module *moduleCreate(Engine *engine) {
    return new MotionTools(engine);
}

MotionTools::MotionTools(Engine *engine) :
        Module(engine) {
    PropertyEdit::registerEditorFactory(ConditionPropertyEditor::createEditor);
}

MotionTools::~MotionTools() {
    PropertyEdit::unregisterEditorFactory(ConditionPropertyEditor::createEditor);
}

const char *MotionTools::metaInfo() const {
    return meta;
}

void *MotionTools::getObject(const char *name) {
    if(strcmp(name, "AnimationBuilderSettings") == 0) {
        return new AnimationControllerBuilder;
    } else if(strcmp(name, "AnimationEdit") == 0) {
        return new AnimationEdit;
    } else if(strcmp(name, "AnimationControllerEdit") == 0) {
        return new AnimationControllerEdit;
    }
    return nullptr;
}
