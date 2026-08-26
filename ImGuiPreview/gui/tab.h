#pragma once
#include "element.h"
#include <string>
#include <vector>

namespace MenuSystem {
    class Tab {
        friend class c_form;
    protected:
        std::string m_title;
        std::string m_icon;
        std::vector<std::vector<c_element*>> m_columns;
        std::vector<std::string> m_column_titles;
        size_t m_column_count = 1;

    public:
        virtual ~Tab() {
            for (auto& col : m_columns)
                for (auto* elem : col) delete elem;
        }

        void SetTitle(const std::string& title) { m_title = title; }
        const std::string& GetTitle() const { return m_title; }
        void SetIcon(const std::string& icon) { m_icon = icon; }
        const std::string& GetIcon() const { return m_icon; }

        void SetColumnCount(size_t count) {
            if (count == 0) count = 1;
            m_column_count = count;
            m_columns.resize(m_column_count);
            m_column_titles.resize(m_column_count);
        }

        size_t GetColumnCount() const { return m_column_count; }

        void SetColumnTitle(size_t column, const std::string& title) {
            if (column >= m_column_count) return;
            m_column_titles[column] = title;
        }

        const std::string& GetColumnTitle(size_t column) const {
            static const std::string empty;
            if (column >= m_column_count || m_column_titles.empty()) return empty;
            return m_column_titles[column];
        }

        const std::vector<c_element*>& GetElements(int column) const {
            static const std::vector<c_element*> empty;
            if (column < 0 || static_cast<size_t>(column) >= m_column_count)
                return empty;
            return m_columns[column];
        }

        void RegisterElement(c_element* elem, int column = 0) {
            if (!elem) return;
            if (m_columns.empty()) SetColumnCount(m_column_count);
            if (column < 0) column = 0;
            if (static_cast<size_t>(column) >= m_column_count)
                column = static_cast<int>(m_column_count - 1);
            m_columns[column].push_back(elem);
        }

        virtual void init() = 0;
    };
}
