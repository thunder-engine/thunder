/*
    This file is part of Thunder Engine.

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
#ifndef RCC_H
#define RCC_H

#include <map>
#include <string>
#include <utility>
#include <vector>

using ResourceCompilerFile = std::pair<std::string, std::string>;

int runResourceCompiler(int argc, char *argv[],
                        const std::map<std::string, std::string> &sourceOverrides = {},
                        const std::map<std::string, std::string> &resourceNameOverrides = {},
                        const std::vector<ResourceCompilerFile> &additionalFiles = {});

#endif // RCC_H
