// For compilers that support precompilation, includes "wx/wx.h".
#include "wx/wxprec.h"


#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#include "../sample.xpm"

#include "wx/apptrait.h"
#include "wx/datetime.h"
#include "wx/filename.h"
#include "wx/image.h"
#include "wx/bookctrl.h"
#include "wx/artprov.h"
#include "wx/imaglist.h"
#include "wx/minifram.h"
#include "wx/sysopt.h"
#include "wx/notifmsg.h"
#include "wx/generic/notifmsg.h"
#include "wx/modalhook.h"

#if defined(__WXMSW__) && wxUSE_TASKBARICON
#include "wx/taskbar.h"
#endif

#if wxUSE_RICHMSGDLG
    #include "wx/richmsgdlg.h"
#endif // wxUSE_RICHMSGDLG

#if wxUSE_COLOURDLG
    #include "wx/colordlg.h"
#endif // wxUSE_COLOURDLG

#if wxUSE_CHOICEDLG
    #include "wx/choicdlg.h"
#endif // wxUSE_CHOICEDLG

#include "wx/rearrangectrl.h"
#include "wx/addremovectrl.h"

#if wxUSE_STARTUP_TIPS
    #include "wx/tipdlg.h"
#endif // wxUSE_STARTUP_TIPS

#if wxUSE_TIPWINDOW
    #include "wx/tipwin.h"
#endif // wxUSE_TIPWINDOW

#if wxUSE_PROGRESSDLG
#if wxUSE_STOPWATCH
    #include "wx/datetime.h"      // wxDateTime
#endif

    #include "wx/progdlg.h"
#endif // wxUSE_PROGRESSDLG

#include "wx/appprogress.h"

#if wxUSE_ABOUTDLG
    #include "wx/aboutdlg.h"

    // these headers are only needed for custom about dialog
    #include "wx/statline.h"
    #include "wx/generic/aboutdlgg.h"
#endif // wxUSE_ABOUTDLG

#if wxUSE_BUSYINFO
    #include "wx/busyinfo.h"
#endif // wxUSE_BUSYINFO

#if wxUSE_NUMBERDLG
    #include "wx/numdlg.h"
#endif // wxUSE_NUMBERDLG

#if wxUSE_FILEDLG
    #include "wx/filedlg.h"
    #include "wx/filedlgcustomize.h"
#endif // wxUSE_FILEDLG

#if wxUSE_DIRDLG
    #include "wx/dirdlg.h"
#endif // wxUSE_DIRDLG

#if wxUSE_FONTDLG
    #include "wx/fontdlg.h"
#endif // wxUSE_FONTDLG

#if wxUSE_FINDREPLDLG
    #include "wx/fdrepdlg.h"
#endif // wxUSE_FINDREPLDLG

#if wxUSE_INFOBAR
    #include "wx/infobar.h"
#endif // wxUSE_INFOBAR

#include "wx/spinctrl.h"
#include "wx/propdlg.h"
#include "wx/valgen.h"

#include "dialogs.h"

#if wxUSE_CREDENTIALDLG
    #include "wx/creddlg.h"
#endif

#if USE_COLOURDLG_GENERIC
    #include "wx/generic/colrdlgg.h"
#endif // USE_COLOURDLG_GENERIC

#if USE_DIRDLG_GENERIC
    #include "wx/generic/dirdlgg.h"
#endif // USE_DIRDLG_GENERIC

#if USE_FILEDLG_GENERIC
    #include "wx/generic/filedlgg.h"
#endif // USE_FILEDLG_GENERIC

#if USE_FONTDLG_GENERIC
    #include "wx/generic/fontdlgg.h"
#endif // USE_FONTDLG_GENERIC

#include <wx/treectrl.h>
#include <wx/splitter.h>
#include <wx/stdpaths.h>
#include <sqlite3.h>

// 1. Custom item data to store the relative MPD path
class MpdTreeItemData : public wxTreeItemData {
public:
    wxString mpdPath;
    bool isDirectory;
    bool childrenLoaded = false;

    MpdTreeItemData(const wxString& path, bool isDir)
        : mpdPath(path), isDirectory(isDir) {}
};

class MPDFrame : public wxFrame {
public:
    MPDFrame() : wxFrame(NULL, wxID_ANY, "Custom MPD Client", wxDefaultPosition, wxSize(900, 600)) {
        // Use a SplitterWindow to hold the TreeCtrl on the left and Status on the right
        wxSplitterWindow* splitter = new wxSplitterWindow(this, wxID_ANY);

        m_treeCtrl = new wxTreeCtrl(splitter, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                    wxTR_DEFAULT_STYLE | wxTR_HIDE_ROOT);
        m_statusText = new wxTextCtrl(splitter, wxID_ANY, "Connecting...",
                                      wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);

        splitter->SplitVertically(m_treeCtrl, m_statusText, 350);
        splitter->SetMinimumPaneSize(150);

        // Bind Tree Events
        m_treeCtrl->Bind(wxEVT_TREE_ITEM_EXPANDING, &MPDFrame::OnTreeExpanding, this);
        m_treeCtrl->Bind(wxEVT_TREE_ITEM_ACTIVATED, &MPDFrame::OnTreeActivated, this);

        // Open ~/db/music.db in read-only mode
        wxString dbPath = wxGetHomeDir() + "/db/music.db";
        if (sqlite3_open_v2(dbPath.utf8_str(), &m_db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK) {
            wxTreeItemId rootId = m_treeCtrl->AddRoot("Music Library", -1, -1, new MpdTreeItemData("", true));
            LoadDirectoryFromSqlite(rootId, "");
        } else {
            m_statusText->AppendText("\nError: Could not open ~/db/music.db");
        }

        // Bind your existing background socket thread event
        Bind(wxEVT_MPD_UPDATE, &MPDFrame::OnMPDUpdate, this);

        MPDWorkerThread* thread = new MPDWorkerThread(this);
        if (thread->Run() != wxTHREAD_NO_ERROR) {
            m_statusText->SetValue("Error: Could not spin up protocol thread.");
        }
    }

    ~MPDFrame() {
        if (m_db) {
            sqlite3_close(m_db);
        }
    }

private:
    void LoadDirectoryFromSqlite(wxTreeItemId parentId, const wxString& dirPath) {
        if (!m_db) return;

        std::string prefix = dirPath.ToStdString();
        if (!prefix.empty() && prefix.back() != '/') {
            prefix += '/';
        }
        int prefixLen = static_cast<int>(prefix.length());

        // Adjust table 'tracks' and column 'path' to match your schema
        const char* sql = R"(
            SELECT DISTINCT
                CASE
                    WHEN INSTR(SUBSTR(path, ?2 + 1), '/') > 0
                    THEN SUBSTR(SUBSTR(path, ?2 + 1), 1, INSTR(SUBSTR(path, ?2 + 1), '/') - 1)
                    ELSE SUBSTR(path, ?2 + 1)
                END AS name,
                CASE
                    WHEN INSTR(SUBSTR(path, ?2 + 1), '/') > 0 THEN 1
                    ELSE 0
                END AS is_dir
            FROM tracks
            WHERE SUBSTR(path, 1, ?2) = ?1
              AND LENGTH(path) > ?2
            ORDER BY is_dir DESC, name ASC;
        )";

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            m_statusText->AppendText("\nSQLite Error: " + wxString::FromUTF8(sqlite3_errmsg(m_db)));
            return;
        }

        sqlite3_bind_text(stmt, 1, prefix.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, prefixLen);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* nameUtf8 = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            bool isDir = sqlite3_column_int(stmt, 1) == 1;

            wxString label = wxString::FromUTF8(nameUtf8);
            wxString fullMpdPath = wxString::FromUTF8(prefix) + label;

            wxTreeItemId itemId = m_treeCtrl->AppendItem(
                parentId, label, -1, -1, new MpdTreeItemData(fullMpdPath, isDir)
            );

            if (isDir) {
                m_treeCtrl->AppendItem(itemId, "Loading...");
            }
        }

        sqlite3_finalize(stmt);
    }

    void OnTreeExpanding(wxTreeEvent& event) {
        wxTreeItemId itemId = event.GetItem();
        auto* data = dynamic_cast<MpdTreeItemData*>(m_treeCtrl->GetItemData(itemId));

        if (data && data->isDirectory && !data->childrenLoaded) {
            m_treeCtrl->Freeze();
            m_treeCtrl->DeleteChildren(itemId);
            LoadDirectoryFromSqlite(itemId, data->mpdPath);
            data->childrenLoaded = true;
            m_treeCtrl->Thaw();
        }
    }

    void OnTreeActivated(wxTreeEvent& event) {
        wxTreeItemId itemId = event.GetItem();
        auto* data = dynamic_cast<MpdTreeItemData*>(m_treeCtrl->GetItemData(itemId));

        if (data) {
            // Send this path to your MPD worker thread / socket
            // e.g., SendMPDCommand("add \"" + data->mpdPath + "\"\nplay\n");
            m_statusText->SetValue("Selected MPD Path: " + data->mpdPath);
        }
    }

    void OnMPDUpdate(wxThreadEvent& event) {
        wxString rawPayload = event.GetString();
        m_statusText->SetValue(rawPayload);
    }

    wxTreeCtrl* m_treeCtrl = nullptr;
    wxTextCtrl* m_statusText = nullptr;
    sqlite3* m_db = nullptr;
};

// Standard application initialization boilerplate
class MPDApp : public wxApp {
public:
    virtual bool OnInit() override {
        MPDFrame* frame = new MPDFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(MPDApp);
