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

#include "abstractitemmodel.h"

/*!
    \class AbstractItemModel
    \brief The AbstractItemModel class defines the interface for item-based models.
    \since Next 1.0
    \inmodule Core

    AbstractItemModel provides a standard interface for representing
    hierarchical data as a list of items. Subclasses must implement
    the pure virtual methods to provide the actual data.

    \sa ModelIndex
 */
/*!
    \enum AbstractItemModel::Roles

    This enum defines the standard roles for data access.

    \value DisplayRole \c The display text role.
    \value DecorationRole \c The decoration (icon) role.
    \value EditRole \c The editable text role.
    \value ToolTipRole \c The tool tip role.
    \value UserRole \c The user-defined role.
 */
/*!
    \enum AbstractItemModel::ItemFlag

    This enum defines the flags for items.

    \value NoItemFlags \c No flags.
    \value ItemIsSelectable \c The item is selectable.
    \value ItemIsEditable \c The item is editable.
 */
/*!
    \fn virtual AbstractItemModel::~AbstractItemModel()

    Destroys the model.
 */
/*!
    \fn virtual int AbstractItemModel::rowCount(const ModelIndex &parent) const

    Returns the number of rows for the given \a parent.
 */
/*!
    \fn virtual int AbstractItemModel::columnCount(const ModelIndex &parent) const

    Returns the number of columns for the given \a parent.
 */
/*!
    \fn virtual ModelIndex AbstractItemModel::index(int row, int column, const ModelIndex &parent) const

    Returns the ModelIndex for the item with the given \a row and \a column under the \a parent.
 */
/*!
    \fn virtual ModelIndex AbstractItemModel::parent(const ModelIndex &index) const

    Returns the ModelIndex of the parent for the given \a index.
 */
/*!
    \fn virtual Variant AbstractItemModel::data(const ModelIndex &index, int role) const

    Returns the data for the given \a index with the specified \a role.
 */
/*!
    \fn virtual bool AbstractItemModel::setData(const ModelIndex &index, const Variant &value, int role)

    Sets the data for the given \a index with the specified \a role to \a value.
    Returns true if the data was set successfully; otherwise returns false.
 */
/*!
    \fn virtual int AbstractItemModel::flags(const ModelIndex &index) const

    Returns the item flags for the given \a index.
 */
/*!
    Creates a ModelIndex for the item with the given \a row, \a column and \a uuid.
 */
ModelIndex AbstractItemModel::createIndex(int row, int column, uint32_t uuid) const {
    ModelIndex result;
    result.m_row = row;
    result.m_column = column;
    result.m_uuid = uuid;
    result.m_model = this;

    return result;
}

/*!
    Creates a ModelIndex for the item with the given \a row, \a column, \a uuid and \a parent.
 */
ModelIndex AbstractItemModel::createIndex(int row, int column, uint32_t uuid, const ModelIndex &parent) const {
    ModelIndex result = createIndex(row, column, uuid);
    result.m_parentIndex = std::make_shared<ModelIndex>(parent);
    return result;
}
