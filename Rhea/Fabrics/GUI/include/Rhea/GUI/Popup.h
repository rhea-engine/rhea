/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_GUI_POPUP_H
#define RHEA_GUI_POPUP_H

#include "Widget.h"
#include "Dialog.h"

namespace rhea
{
	class Popup : public Dialog
	{
		RECLASS(Popup, Dialog, "//meworla/gui/popup")
	public:
        Popup(std::string path_name, std::string type_name)
            : Dialog(path_name, type_name)
        {
            setToplevel(true);
        }

        void setAnchorRect(Vector2 position, Vector2 size);

        void onSetPosition() override;

        const std::string getSelector() override
        {
            return "Popup";
        }

    private:
        Vector2 m_anchor_pos{ 0.0f, 0.0f };
        Vector2 m_anchor_size{ 0.0f, 0.0f };
	};
}

#endif // RHEA_GUI_POPUP_H