#pragma once
#include <string>
#include <vector>
#include <functional>

namespace MenuSystem {
    class Tab;

    class c_element {
        friend class Tab;
    protected:
        std::string m_id;
        std::string m_label;
        bool m_visible = true;

    public:
        virtual ~c_element() = default;
        const std::string& GetId() const { return m_id; }
        bool ShouldShow() const { return m_visible; }
        virtual void Render() = 0;
    };
}
