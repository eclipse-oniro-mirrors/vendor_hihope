# Copyright (C) 2026 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

def patch_target(target):
    # Link the product archive, which carries ai_sample and its SYS_RUN entry.
    target["ws63-liteos-app"]["ram_component"] += ["product"]

    # The nearlink_dk_3863 product disables the stock SDK AT engine.
    # Remove AT_COMMAND unconditionally so UART0 remains available for
    # either hdc_lite or a future debug channel.
    target["ws63-liteos-app"]["defines"] = [
        item for item in target["ws63-liteos-app"]["defines"]
        if item != "AT_COMMAND"
    ]
    print("  [nearlink patch] removed AT_COMMAND from ws63-liteos-app")
