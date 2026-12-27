#pragma once

#include <composia/Material3.hpp>
#include <composia/List.hpp>

namespace composia::material3::detail {

bool auto_hide_scrollbars() noexcept;

controls::List::RowRenderer rows(const controls::List&, const Theme&, controls::List* view = nullptr);
}
