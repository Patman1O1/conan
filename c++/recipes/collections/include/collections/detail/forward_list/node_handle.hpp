#ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP
#define COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP

// ISO C++ Includes
#include <memory>

// Local Includes
#include "collections/detail/forward_list/node.hpp"

namespace collections::detail::forward_list {
    template<typename T, typename Allocator = std::allocator<T>>
    class node_handle {};
} // namespace collections::detail::forward_list

#endif // #ifndef COLLECTIONS_DETAIL_FORWARD_LIST_NODE_HANDLE_HPP
