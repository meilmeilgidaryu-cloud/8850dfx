/*
 * FxSound string-array append helper for the embedded DSP.
 * Upstream revision: 7d854a228120aaa425f40215816bd79309d27cf9
 * Kept separate from the desktop's file/preset enumeration utilities.
 */
#include "codedefs.h"
#include "pt_defs.h"
#include "slout.h"
#include "pstr.h"
#include <algorithm>
#include <cwchar>
#include <cstdlib>

int PT_DECLSPEC pstrAddStringToStringList_Wide(
    wchar_t ***wcppp_array, int original_length, wchar_t *new_string,
    int allow_duplicates, int sort, int case_sensitive, int max_string_length,
    int *new_length)
{
    if (new_length == nullptr || wcppp_array == nullptr || new_string == nullptr ||
        max_string_length <= 0 || original_length < 0)
        return NOT_OKAY;

    *new_length = original_length;
    if (!allow_duplicates && *wcppp_array != nullptr)
    {
        for (int i = 0; i < original_length; ++i)
        {
            const int comparison = case_sensitive
                ? std::wcscmp((*wcppp_array)[i], new_string)
                : _wcsicmp((*wcppp_array)[i], new_string);
            if (comparison == 0)
                return OKAY;
        }
    }

    auto **expanded = static_cast<wchar_t **>(
        std::realloc(*wcppp_array, static_cast<size_t>(original_length + 1) * sizeof(wchar_t *)));
    if (expanded == nullptr)
        return NOT_OKAY;
    *wcppp_array = expanded;

    auto *copy = static_cast<wchar_t *>(
        std::calloc(static_cast<size_t>(max_string_length), sizeof(wchar_t)));
    if (copy == nullptr)
        return NOT_OKAY;
    std::wcsncpy(copy, new_string, static_cast<size_t>(max_string_length - 1));
    (*wcppp_array)[original_length] = copy;
    *new_length = original_length + 1;

    if (sort)
    {
        const auto comparator = [case_sensitive](const wchar_t *a, const wchar_t *b)
        {
            return case_sensitive ? std::wcscmp(a, b) < 0 : _wcsicmp(a, b) < 0;
        };
        std::sort(*wcppp_array, *wcppp_array + *new_length, comparator);
    }
    return OKAY;
}
