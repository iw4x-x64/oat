#pragma once
#include "MenuFileParserState.h"
#include "Parsing/Simple/Expression/ISimpleExpression.h"
#include "Parsing/TokenPos.h"

#include <memory>
#include <utility>

namespace menu
{
    class MenuFileCommonOperations
    {
    public:
        static void EnsureIsNumericExpression(const MenuFileParserState* state, const TokenPos& pos, const ISimpleExpression& expression);
        static void EnsureIsStringExpression(const MenuFileParserState* state, const TokenPos& pos, const ISimpleExpression& expression);

        template<typename T> static void SetVisibleCondition(T& target, std::unique_ptr<ISimpleExpression> value)
        {
            target.m_visible_expression = std::move(value);
            target.m_has_visible_condition = true;
        }

        template<typename T> static void SetVisible(T& target, std::unique_ptr<ISimpleExpression> value)
        {
            if (!value->IsStatic())
            {
                SetVisibleCondition(target, std::move(value));
                return;
            }

            if (!target.m_has_visible_condition && value->EvaluateStatic().IsTruthy())
                target.m_visible_expression = std::move(value);
        }
    };
} // namespace menu
