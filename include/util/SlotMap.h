//
// Created by Tony Horrobin on 16/08/2026.
//

#pragma once

#include "core/ConfigurationElement.h"
#include "io/OutputStream.h"
#include "io/InputStream.h"
#include "util/Searchable.h"

#include <cstdint>
#include <vector>
#include <string_view>
#include <iostream>

namespace dagbase
{
    //! \class SlotMap
    //! A class template for a growable slot map
    //! This is backed by an array providing contiguous storage so that
    //! insertion is amortised O(1)
    //! erasure is O(1)
    //! access is O(1)
    //! handles are stable and validated when used to access an element.
    //! \note T must be default-constructible
    //! \note references are invalidated when the underlying array grows
    template<typename ID, typename T>
    class SlotMap
    {
    public:
        //! \class Ident
        //! An identifier for a slot
        struct Ident
        {
            //! A sentinal value for an index, used to mean there is nothing there.
            //! \note The freeHead takes on this value if there are no free slots.
            static constexpr std::uint32_t INVALID_INDEX = ~0U;

            //! Configure members from a config tree.
            void configure(ConfigurationElement& config)
            {
                ConfigurationElement::readConfig(config, "index", &index);
                ConfigurationElement::readConfig(config, "gen", &gen);
            }

            //! Equality comparison, required to satisfy the compiler.
            bool operator==(const Ident& other) const
            {
                return index == other.index && gen == other.gen;
            }

            //! Output operator, useful for pretty-printing in tests.
            friend
            std::ostream& operator<<(std::ostream& str, const Ident& value)
            {
                str << "SlotMap.Ident { index: " << value.index << ", gen: " << value.gen << " }";

                return str;
            }

            OutputStream& writeToStream(OutputStream& str) const
            {
                index.writeToStream(str);
                str.writeUInt32(gen);

                return str;
            }

            InputStream& readFromStream(InputStream& str)
            {
                index.readFromStream(str);
                str.readUInt32(&gen);

                return str;
            }

            //! The index into the slot map backing array.
            ID index{ID::INVALID_ID};
            //! The generation, used to determine the validity of an identifer against a slot.
            //! \note Zero means a slot is free and the index points to the next free slot.
            std::uint32_t gen{0};
        };

        //! \class Item
        //! Put the item first so we can cast a pointer to T to a pointer to Item safely.
        //! \note This struct must have standard layout or a static assertion will fire.
        //! Having standard layout makes the casting of T* to Item* safe.
        //! It means we must be careful about inheritance and virtual functions are typically not allowed.
        struct Item
        {
            T item;
            Ident id;

//            static_assert(std::is_standard_layout_v<T>, "T must have a standard layout");
            template<typename ...Args>
            Item(Args&&... args)
                :
                item(std::forward<Args>(args)...)
            {
                // Do nothing.
            }

            bool operator==(const Item& other) const
            {
                return id == other.id && item == other.item;
            }
        };

//        static_assert(std::is_standard_layout_v<Item>, "Item must have a standard layout");

        using Array = std::vector<Item>;

        SlotMap() = default;

        explicit SlotMap(std::size_t count)
        {
            _data.reserve(count);
        }

        typename Array::iterator begin()
        {
            return _data.begin();
        }

        typename Array::const_iterator begin() const
        {
            return _data.begin();
        }

        typename Array::iterator end()
        {
            return _data.end();
        }

        typename Array::const_iterator end() const
        {
            return _data.end();
        }

        //! Allocate an item, either by growing the array or using a free entry.
        //! \note Runs in amortised constant time because an allocation may be necessary.
        //! \note Invalidates references if an allocation in the underlying array occurs.
        template<typename... Args>
        Item* alloc(Args&&... args)
        {
            if (_freeHead == Ident::INVALID_INDEX)
            {
                _data.emplace_back(std::forward<Args>(args)...);
                _data.back().id.index = _data.size()-1;
                _data.back().id.gen = _nextGen;
                ++_size;
                return &_data.back();
            }
            auto lastIndex = _data[_freeHead].id.index;
            new (&_data[_freeHead]) Item(std::forward<Args>(args)...);
            _data[_freeHead].id.gen = _nextGen;
            _data[_freeHead].id.index = _freeHead;
            auto retval = &_data[_freeHead];
            _freeHead = lastIndex;
            ++_size;

            return retval;
        }

        //! Deallocate an item, rendering identifiers to it invalid.
        //! \note This is accomplished by incrementing the generation counter.
        void free(Item* item)
        {
            //item->item.T::~T();

            if (_freeHead == Ident::INVALID_INDEX)
            {
                _freeHead = item->id.index;
                item->id.index = Ident::INVALID_INDEX;
            }
            else
            {
                auto oldFreeHead = _freeHead;
                _freeHead = item->id.index;
                item->id.index = oldFreeHead;

            }

            item->id.gen = 0;
            ++_nextGen;
            --_size;
        }

        //! \return The identifier for a value.
        //! \note Uses the fact that an Item has the T as its first element
        //! so that a cast between pointers is safe.
        Ident id(Item* item)
        {
            return item->id;
        }

        //! \return A reference to an item
        //! \note The identifier must be valid
        Item& get(Ident id)
        {
            return _data[id.index];
        }

        //! Try to get an item.
        //! \retval Pointer to the item if the identifier is valid, as determined by isValid().
        //! \retval nullptr otherwise.
        T* tryGet(Ident id)
        {
            if (isValid(id))
            {
                return &_data[id.index].item;
            }

            return nullptr;
        }

        const T* tryGet(Ident id) const
        {
            if (isValid(id))
            {
                return &_data[id.index].item;
            }

            return nullptr;
        }

        //! Determine whether a given identifier is valid
        //! \note The index must be in range and the generation must match the one in the slot.
        bool isValid(Ident id) const
        {
            return id.index < _data.size() && _data[id.index].id.gen == id.gen;
        }

        //! \return The number of elements in the array.
        std::uint32_t size() const
        {
            return _size;
        }

        bool operator==(const SlotMap& other) const
        {
            if (other._size != _size)
                return false;

            if (other._nextGen != _nextGen)
                return false;

            if (other._freeHead != _freeHead)
                return false;

            if (!(other._data == _data))
                return false;

            return true;
        }

        //! \return An attribute given by the path
        //! Supported attributes:size, nextGen, freeHead
        //! \note Typically used to support assertions in tests.
        Variant find(std::string_view path) const
        {
            Variant retval;

            retval = findEndpoint(path, "size", size());
            if (retval.has_value())
                return retval;

            retval = findEndpoint(path, "nextGen", _nextGen);
            if (retval.has_value())
                return retval;

            retval = findEndpoint(path, "freeHead", _freeHead);
            if (retval.has_value())
                return retval;

            return {};
        }
    private:
        //! The data array, consisting of the element type and an identifier.
        Array _data;
        //! The number of elements in use.
        std::uint32_t _size{0};
        //! The next generation to be used, indicates a free slot if zero.
        std::uint32_t _nextGen{1};
        //! The start of the free slot list.
        std::uint32_t _freeHead{Ident::INVALID_INDEX};
    };

}
