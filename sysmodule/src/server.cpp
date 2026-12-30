// Copyright (c) 2024 averne
//
// This file is part of Fizeau.
//
// Fizeau is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// Fizeau is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with Fizeau.  If not, see <http://www.gnu.org/licenses/>.

#include <cstring>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <algorithm>

#include <common.hpp>

#include "server.hpp"

namespace fz {

namespace {

Result invalid_request() {
    return MAKERESULT(10, 221);
}

bool has_payload(const IpcServerRequest *r, std::size_t size) {
    return r->data.ptr && r->data.size >= size;
}

template <typename T>
bool parse_request(const IpcServerRequest *r, const T *&out) {
    if (!has_payload(r, sizeof(T)))
        return false;
    if (*reinterpret_cast<const std::uint32_t *>(r->data.ptr) != FIZEAU_IPC_MAGIC)
        return false;
    out = reinterpret_cast<const T *>(r->data.ptr);
    return true;
}

} // namespace

#define SET_OUTDATA(v) ({                               \
    *(std::remove_cvref_t<decltype(v)> *)out_data = v;  \
    *out_datasize = sizeof(v);                          \
})

Result Server::command_handler(void *userdata, const IpcServerRequest *r, u8 *out_data, size_t *out_datasize) {
    auto *self = static_cast<Server *>(userdata);

    switch (r->data.cmdId) {
        case FizeauCommandId_GetIsActive: {
            SET_OUTDATA(self->context.is_active);
            break;
        }
        case FizeauCommandId_SetIsActive: {
            if (!has_payload(r, sizeof(bool)))
                return invalid_request();
            auto prev_active = std::exchange(self->context.is_active, *(bool *)r->data.ptr);

            if (prev_active != self->context.is_active)
                self->profile.update_active();

            break;
        }
        case FizeauCommandId_GetProfile: {
            if (!has_payload(r, sizeof(FizeauProfileId)))
                return invalid_request();
            auto id = *(FizeauProfileId *)r->data.ptr;
            if (id < FizeauProfileId_Profile1 || id > FizeauProfileId_Profile4)
                return FIZEAU_MAKERESULT(INVALID_PROFILEID);

            SET_OUTDATA(self->context.profiles[id]);
            break;
        }
        case FizeauCommandId_SetProfile: {
            constexpr auto profile_offset = std::max(alignof(FizeauProfileId), alignof(FizeauProfile));
            if (!has_payload(r, profile_offset + sizeof(FizeauProfile)))
                return invalid_request();
            auto id = *(FizeauProfileId *)r->data.ptr;
            if (id < FizeauProfileId_Profile1 || id > FizeauProfileId_Profile4)
                return FIZEAU_MAKERESULT(INVALID_PROFILEID);

            self->context.profiles[id] = *(FizeauProfile *)((std::uint8_t *)r->data.ptr + profile_offset);

            if (id == self->context.internal_profile || id == self->context.external_profile) {
                if (auto rc = self->profile.apply(); R_FAILED(rc))
                    return rc;
            }

            break;
        }
        case FizeauCommandId_GetActiveProfileId: {
            if (!has_payload(r, sizeof(bool)))
                return invalid_request();
            auto external = *(bool *)r->data.ptr;
            SET_OUTDATA(!external ? self->context.internal_profile : self->context.external_profile);
            break;
        }
        case FizeauCommandId_SetActiveProfileId: {
            constexpr auto id_offset = std::max(alignof(bool), alignof(FizeauProfileId));
            if (!has_payload(r, id_offset + sizeof(FizeauProfileId)))
                return invalid_request();
            auto external = *(bool *)r->data.ptr;
            auto id = *(FizeauProfileId *)((std::uint8_t *)r->data.ptr + id_offset);
            if (id < FizeauProfileId_Profile1 || id > FizeauProfileId_Profile4)
                return FIZEAU_MAKERESULT(INVALID_PROFILEID);

            (!external ? self->context.internal_profile : self->context.external_profile) = id;

            if (auto rc = self->profile.apply(); R_FAILED(rc))
                return rc;

            break;
        }
        case FizeauCommandId_SetDc: {
            const FizeauSetDcRequest *req = nullptr;
            if (!parse_request(r, req))
                return invalid_request();
            self->context.dc = static_cast<DcDimming>(std::clamp<unsigned>(req->dc, MIN_DC, MAX_DC));

            if (auto rc = self->profile.apply(); R_FAILED(rc))
                return rc;

            break;
        }
        case FizeauCommandId_GetAbiVersion: {
            SET_OUTDATA(FIZEAU_ABI_VERSION);
            break;
        }
        default:
            return invalid_request();
    }

    return 0;
}

} // namespace fz
