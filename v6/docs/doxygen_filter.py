# Copyright 2026 Khalil Estell and the libhal contributors
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""Render inline version namespaces with the public spelling used by callers."""

from pathlib import Path
import re
import sys

# Doxygen otherwise drops the outer namespace in C++23's nested inline syntax.
# hal::inline v6 becomes hal, and hal::views::inline v6 becomes hal::views.
source = Path(sys.argv[1]).read_text()
source = re.sub(r"\bnamespace\s+(hal(?:::\w+)*)::inline\s+v[0-9]+",
                r"namespace \1", source)
# Breathe leaves the namespace out of the name of a function, enum or variable
# in a Doxygen group: as_bytes rather than hal::as_bytes. Other libraries' docs
# can't link to it then, so only the groups that a page shows as a whole stay.
source = re.sub(r"@ingroup (?!(?:LambdaAdapters|Math|UnitsUtils)\b)\w+", "", source)
sys.stdout.write(source)
