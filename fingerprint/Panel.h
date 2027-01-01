/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/** The display, as seen by the optical fingerprint sensor under it. */
class Panel {
  public:
    virtual ~Panel() = default;
    /** Whether the panel is powered, in any mode. */
    virtual bool isOn() = 0;
    /** Lights only the area over the sensor (local HBM). */
    virtual bool light(bool on) = 0;
};

/** The panel of ctwo, through the display service of Motorola. */
class CtwoPanel : public Panel {
  public:
    bool isOn() override;
    bool light(bool on) override;
};
