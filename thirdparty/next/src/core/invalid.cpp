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

#include "invalid.h"
#include "objectsystem.h"

Invalid::Invalid() {

}

Invalid::~Invalid() {
    ObjectSystem::removeInvalid(this);
}

void Invalid::loadData(const VariantList &data) {
    m_data = data;
}

VariantList Invalid::saveData() const {
    return m_data;
}

TString Invalid::typeName() const {
    if(m_data.empty()) {
        return TString();
    }
    return m_data.front().toString();
}
