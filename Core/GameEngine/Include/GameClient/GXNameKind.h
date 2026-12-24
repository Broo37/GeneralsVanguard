// GeneralsX @feature The thing pictured on a button, which is not always the button's command: a build-queue slot
// holds a cancel command and shows a unit. GX_NAME_NONE draws no name. See GadgetButtonSetNameSource.
// Its own header: Gadget.h (PushButtonData) and GadgetPushButton.h (the setter) both need it, and neither includes
// the other.

#pragma once

enum GXNameKind { GX_NAME_NONE = 0, GX_NAME_BUTTON, GX_NAME_THING, GX_NAME_UPGRADE };
