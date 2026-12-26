// ParamEdit.hpp — a minimal "edit a plugin param" callback for composite widgets that drive more
// than one param (an envelope graph's points, ModicumFM's ratio knob).
// The UI implements it with DPF's editParameter(begin) / setParameterValue / editParameter(end),
// so hosts see a proper begin/change/end gesture per param for automation recording.

#pragma once

#include "NanoVG.hpp"

#include <cstdint>

START_NAMESPACE_DGL

class ParamEditCallback
{
public:
    virtual ~ParamEditCallback() {}
    virtual void paramEditBegin(uint32_t paramId) = 0;
    virtual void paramEditChange(uint32_t paramId, float value) = 0;
    virtual void paramEditEnd(uint32_t paramId) = 0;
};

END_NAMESPACE_DGL

