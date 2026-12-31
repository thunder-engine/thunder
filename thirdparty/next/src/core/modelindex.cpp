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

#include "core/modelindex.h"

#include "core/abstractitemmodel.h"

/*!
    \class ModelIndex
    \brief The ModelIndex class identifies a single item in a model.
    \since Next 1.0
    \inmodule Core

    A ModelIndex holds the row, column and internal identifier of an item
    in an AbstractItemModel. It is created by AbstractItemModel::createIndex().

    \sa AbstractItemModel
 */
/*!
    Constructs an invalid ModelIndex.
 */
ModelIndex::ModelIndex() :
    m_model(nullptr),
    m_parentIndex(nullptr),
    m_row(-1),
    m_column(0),
    m_uuid(0) {
}

/*!
    Returns true if the index is valid; otherwise returns false.
 */
bool ModelIndex::isValid() const {
    return m_model != nullptr && m_row >= 0;
}

/*!
    Returns the row of the item.
 */
int ModelIndex::row() const {
    return m_row;
}

/*!
    Returns the column of the item.
 */
int ModelIndex::column() const {
    return m_column;
}

/*!
    Returns the model that owns the item.
 */
const AbstractItemModel *ModelIndex::model() const {
    return m_model;
}

/*!
    Returns the parent ModelIndex of the item.
 */
ModelIndex ModelIndex::parent() const {
    if(m_parentIndex) {
        return *m_parentIndex;
    }
    return m_model ? m_model->parent(*this) : ModelIndex();
}

/*!
    Returns the internal identifier of the item.
 */
uint32_t ModelIndex::internalId() const {
    return m_uuid;
}

/*!
    Returns true if this index is equal to \a other; otherwise returns false.
 */
bool ModelIndex::operator==(const ModelIndex &other) const {
    return m_model == other.m_model && m_row == other.m_row && m_column == other.m_column && m_uuid == other.m_uuid;
}

/*!
    Returns true if this index is not equal to \a other; otherwise returns false.
 */
bool ModelIndex::operator!=(const ModelIndex &other) const {
    return !(*this == other);
}
