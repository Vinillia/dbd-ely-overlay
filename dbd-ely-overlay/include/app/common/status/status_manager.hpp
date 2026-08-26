#pragma once

#include <imgui.h>

#include <string>
#include <vector>
#include <algorithm>

#include <app/common/status/status.hpp>
#include <app/common/config.hpp>

namespace overlay
{
    class variable_imvec2 : public app::config::variable_vec2
    {
    public:
        using app::config::variable_vec2::variable_vec2;

        variable_imvec2(const ImVec2& v)
        {
            value = { v.x, v.y };
        }

        operator ImVec2() const noexcept
        {
            return ImVec2(value[0], value[1]);
        }

        variable_imvec2& operator=(const ImVec4& v)
        {
            value = { v.x, v.y };
            return *this;
        }
    };

    class status_manager
    {
    public:
        struct object
        {
            std::string name;
            status* status_ = nullptr;
            
            std::unique_ptr<variable_imvec2> position;

            bool visible = true;
            bool locked = false;

            bool hovered = false;

            ImVec2 get_size() const
            {
                return ImVec2(128.0f, 128.0f);
                //return ImVec2((float)status_->get_image()->width(), (float)status_->get_image()->height());
            }
        };

    public:
        status_manager()
        {
            app::config_.add_variable("general", "size", &size_mul);
        }

        void add_status(
            std::string_view name,
            status* status_
        )
        {
            object& obj = objects_.emplace_back();

            obj.status_ = status_;
            obj.position = std::make_unique<variable_imvec2>();
            
            app::config_.add_variable("status", name.data(), obj.position.get());
        }

        void render(bool allow_drag)
        {
            ImGuiIO& io = ImGui::GetIO();
            ImVec2 mouse_pos = io.MousePos;

            update_drag(mouse_pos, allow_drag);
            draw_objects();
        }

        void set_edit_mode(bool edit)
        {
            is_in_edit_mode = edit;
        }

        void set_group(status_group group)
        {
            current_group_ = group;
        }

        status_group get_group() const
        {
            return current_group_;
        }

        void start()
        {
            for (const object& obj : objects_)
            {
                obj.status_->start();
            }
        }

        void reset()
        {
            for (const object& obj : objects_)
            {
                obj.status_->reset();
            }
        }

    private:
        static bool point_in_rect(
            const ImVec2& point,
            const ImVec2& min,
            const ImVec2& max
        )
        {
            return point.x >= min.x &&
                point.y >= min.y &&
                point.x <= max.x &&
                point.y <= max.y;
        }

        bool is_hovered(const object& obj, const ImVec2& mouse_pos) const
        {
            ImVec2 min = *obj.position;
            ImVec2 max = *obj.position + obj.get_size() * size_mul;

            return point_in_rect(mouse_pos, min, max);
        }

        void update_drag(const ImVec2& mouse_pos, bool allow_drag)
        {
            for (auto& obj : objects_)
                obj.hovered = false;

            if (!allow_drag)
            {
                active_index_ = -1;
                return;
            }

            if (active_index_ != -1)
            {
                object& active = objects_[active_index_];

                if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
                {
                    *active.position = ImVec2(
                        mouse_pos.x - drag_offset_.x,
                        mouse_pos.y - drag_offset_.y
                    );

                    clamp_to_screen(active);
                }
                else
                {
                    active_index_ = -1;
                }

                return;
            }

            for (int i = static_cast<int>(objects_.size()) - 1; i >= 0; --i)
            {
                object& obj = objects_[i];

                if (!obj.visible || obj.locked || !obj.status_)
                    continue;

                if (!is_hovered(obj, mouse_pos))
                    continue;

                obj.hovered = true;
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                {
                    active_index_ = i;

                    drag_offset_ = mouse_pos - *obj.position;
                }

                break;
            }
        }

        void draw_objects()
        {
            ImDrawList* draw_list = ImGui::GetForegroundDrawList();

            for (const auto& obj : objects_)
            {
                if (!obj.visible || !obj.status_)
                    continue;

                if (obj.status_->get_group() != current_group_)
                    continue;

                ImVec2 min = *obj.position;
                ImVec2 max = *obj.position + obj.get_size() * size_mul;

                obj.status_->render(min, max, size_mul, is_in_edit_mode);

                if (obj.hovered || is_in_edit_mode)
                {
                    draw_list->AddRect(
                        min,
                        max,
                        IM_COL32(255, 255, 255, 180),
                        0.0f,
                        0,
                        1.0f
                    );
                }
            }
        }

        void clamp_to_screen(object& obj)
        {
            ImGuiViewport* viewport = ImGui::GetMainViewport();

            float min_x = viewport->Pos.x;
            float min_y = viewport->Pos.y;

            float max_x = viewport->Pos.x + viewport->Size.x - obj.get_size().x * size_mul;
            float max_y = viewport->Pos.y + viewport->Size.y - obj.get_size().y * size_mul;

            ImVec2 pos = *obj.position;

            (*obj.position)[0] = std::clamp(pos.x, min_x, max_x);
            (*obj.position)[1] = std::clamp(pos.y, min_y, max_y);
        }

    private:
        std::vector<object> objects_;

        bool is_in_edit_mode = false;

        int active_index_ = -1;
        ImVec2 drag_offset_ = ImVec2(0.0f, 0.0f);

        status_group current_group_ = status_group::killer;

    public:
        app::config::variable_float size_mul = 1.0f;
    };
}