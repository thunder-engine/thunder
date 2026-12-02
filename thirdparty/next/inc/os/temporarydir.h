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

#ifndef TEMPORARYDIR_H
#define TEMPORARYDIR_H

#include <astring.h>

class NEXT_LIBRARY_EXPORT TemporaryDir {
public:
    explicit TemporaryDir(const TString &prefix = TString(), const TString &basePath = TString());

    ~TemporaryDir();

    TemporaryDir(const TemporaryDir &) = delete;
    TemporaryDir &operator = (const TemporaryDir &) = delete;

    bool isValid() const;

    TString path() const;

    TString errorString() const;

    bool remove();

    bool autoRemove() const;
    void setAutoRemove(bool enabled);

private:
    TString m_path;
    TString m_error;

    bool m_valid;
    bool m_autoRemove;

};

#endif // TEMPORARYDIR_H
