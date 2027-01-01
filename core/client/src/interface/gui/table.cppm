// SPDX-FileCopyrightText: (c) 2019 Silverlan <opensource@pragma-engine.com>
// SPDX-License-Identifier: MIT

export module pragma.client:gui.table;

export import :gui.container;

export namespace pragma::gui::types {
	class WITableRow;
	class DLLCLIENT WITableCell : public WIContainer {
	  public:
		WITableCell();
		~WITableCell() override;
		void Initialize() override;
		void OnChildAdded(WIBase *child) override;
		void DoUpdate() override;
		void ApplyStyle(Style &style) override;
		void OnSizeChanged(const Vector2i &oldSize, ChangeSource changeSource) override;
		WIBase *GetFirstElement();
		// Not yet implemented
		void SetRowSpan(int32_t span);
		void SetColSpan(int32_t span);
		int32_t GetRowSpan() const;
		int32_t GetColSpan() const;
		void SetRow(WITableRow *row);
		// The table owns the size of rows, the row owns the size of cells
		void SizeToContents(bool x = true, bool y = true, ChangeSource changeSource = ChangeSource::User) override {}
	  private:
		std::pair<int32_t, int32_t> m_span;
		WIHandle m_row;
		WITableRow *GetRow();
		int32_t m_paddingX = 0;
		int32_t m_spacing = 0;
		bool m_alignRight = false;
	};

	class DLLCLIENT WITable : public WIContainer {
	  public:
		friend WITableRow;
	  public:
		enum class SelectableMode : uint8_t { None = 0u, Single, Multi };

		WITable();
		void OnRemove() override;
		void Initialize() override;
		void SetColumnWidth(unsigned int col, int width);
		virtual WITableRow *AddRow();
		WITableRow *AddHeaderRow();
		void MoveRow(WITableRow *a, WITableRow *pos, bool bAfter = true);
		void SelectRow(WITableRow &row);
		unsigned int GetRowCount() const;
		uint32_t GetRowIndex(WITableRow *pRow) const;
		void RemoveRow(uint32_t rowIdx);
		void SetSortable(bool b);
		bool IsSortable() const;
		void SetSortFunction(const std::function<bool(const WITableRow &, const WITableRow &, uint32_t, bool)> &sortFunc);
		const std::function<bool(const WITableRow &, const WITableRow &, uint32_t, bool)> &GetSortFunction() const;
		void Sort();
		void SetSelectable(SelectableMode mode);
		SelectableMode GetSelectableMode() const;
		void DeselectAllRows();
		void SetScrollable(bool b);
		bool IsScrollable() const;
		// Removes all rows except for the first one, if it's a header row (Unless bAll is set to true)
		void Clear(bool bAll = false);
		WITableRow *GetRow(unsigned int id) const;
		const std::vector<WIHandle> &GetSelectedRows() const;
		WIHandle GetFirstSelectedRow() const;
		void SizeToContents(bool x = true, bool y = true, ChangeSource changeSource = ChangeSource::User) override;
	  protected:
		struct SortData {
			SortData(WITable *t, bool bAsc, unsigned int col);
			bool operator()(const WIHandle &a, const WIHandle &b);
			WITable *table;
			bool ascending;
			unsigned int column;
		};
		void ClearSortableState();
		std::unordered_map<unsigned int, int> m_columnWidths;
		SelectableMode m_selectableMode = SelectableMode::None;
		bool m_bSortable;
		std::function<bool(const WITableRow &, const WITableRow &, uint32_t, bool)> m_sortFunction;
		unsigned int m_sortColumn;
		bool m_bSortAsc;
		WIHandle m_hSortArrow;
		WIHandle m_hScrollContainer;
		bool m_bScrollable;
		std::vector<CallbackHandle> m_sortCallbacks;
		WIHandle m_hRowHeader;
		std::vector<WIHandle> m_rows;
		void UpdateRowStyle(WITableRow &row);
		void UpdateTableBounds();
		void OnRowSelected(WITableRow *row);
		std::vector<WIHandle> m_selectedRows;
		void OnSizeChanged(const Vector2i &oldSize, ChangeSource changeSource) override;
		static bool SortRows(bool bAsc, unsigned int col, const WIHandle &a, const WIHandle &b);
		void Sort(bool bAsc, unsigned int col = 0);
		void DoUpdate() override;
		WITableRow *GetHeaderRow();
		void InitializeRow(WITableRow *row, bool bHeader = false);
		void OnRowCellCreated(WITableCell *cell);
		static void OnHeaderCellPressed(WITableCell *cell);
		static void OnScrollOffsetChanged(unsigned int offset, void *userData);
		virtual void UpdateHeaderRow(WITableRow *pRow);
		virtual float UpdateRows(float yOffset);
		void OnChildAdded(WIBase *child) override;
		void UpdateCell(const WITableCell &cell);
		template<class TRow>
		TRow *AddRow()
		{
			WIBase *parent = this;
			if(m_bScrollable == true && m_hScrollContainer.IsValid())
				parent = m_hScrollContainer.get();
			auto *pRow = WGUI::GetInstance().Create<TRow>(parent);
			auto hRow = pRow->GetHandle();
			pRow->AddStyleClass("table__row");
			hRow->AddStyleClass("table__row--body");
			m_rows.push_back(hRow);
			InitializeRow(pRow, false);
			return pRow;
		}
		friend void WITableCell::SetRowSpan(int32_t span);
		friend void WITableCell::SetColSpan(int32_t span);
	};

	class DLLCLIENT WITableRow : public WIContainer {
	  public:
		WITableRow();
		~WITableRow() override;
		void Initialize() override;
		void OnChildAdded(WIBase *child) override;
		void SetCellWidth(unsigned int col, int width);
		WIHandle SetValue(unsigned int col, std::string val);
		std::string GetValue(uint32_t col) const;
		bool GetValue(uint32_t col, std::string &val) const;
		WITableCell *InsertElement(unsigned int col, WIBase *el);
		WITableCell *InsertElement(unsigned int col, WIHandle hElement);
		util::EventReply MouseCallback(platform::MouseButton button, platform::KeyState state, platform::Modifier mods) override;
		void Select();
		void Deselect();
		bool IsSelected();
		void DoUpdate() override;
		void LayoutCells();
		// Clears the cell, but does NOT remove the cell GUI element!
		void DetachCell(uint32_t colId);
		void AttachCell(uint32_t colid, const WITableCell &cell);
		unsigned int GetCellCount() const;
		WITableCell *GetCell(unsigned int id) const;
		WITable *GetTable();
		void SetTable(WITable *table);
	  protected:
		std::vector<WIHandle> m_cells;
		WIHandle m_table;
		bool m_bSelected;
		std::unordered_map<unsigned int, int> m_cellWidths;
		void SetCellCount(unsigned int numCells);
		void UpdateCell(const WITableCell &cell);
		friend void WITable::UpdateCell(const WITableCell &cell);
		friend void WITableCell::SetRowSpan(int32_t span);
		friend void WITableCell::SetColSpan(int32_t span);
		// The table owns the size of rows, the row owns the size of cells
		void SizeToContents(bool x = true, bool y = true, ChangeSource changeSource = ChangeSource::User) override {}
		void OnSizeChanged(const Vector2i &oldSize, ChangeSource changeSource) override;
	};
};
