//=============================================================================
// SkFileDialogUnix.cpp
// Open and save a file on Linux and the other Unix desktops. Three levels, in
// this order. A level that is not there hands over to the next one.
//   1 portal   org.freedesktop.portal.FileChooser over D-Bus, with GIO. The
//              dialog of the desktop of the user, also inside Flatpak and
//              Snap. Built only when CMake finds gio-2.0 (SK_HAVE_GIO).
//   2 tools    zenity or kdialog, started as a process. Found in PATH.
//   3 (later)  a dialog of our own made with SkUI widgets.
// With none of them the dialog ends with sOk false and a message in the log.
//
// The user can take a long time to answer. The dialog runs in a worker
// thread, so the window keeps painting, and sDone is called later from the
// idle loop of the window, on the main thread. A tWidget timer polls the
// results (tWindow runs the timers from onIdle).
//
// Build notes: link pthread (std::thread) and, with SK_HAVE_GIO, gio-2.0.
// SK_FILEDIALOG_STANDALONE builds the file without the window, for a test:
// sDone is then called from the worker thread.
//=============================================================================
#if (defined(__unix__) && !defined(__APPLE__) && !defined(__EMSCRIPTEN__)) || defined(SK_FILEDIALOG_STANDALONE)

#include "SkFileDialog.hpp"

#ifndef SK_FILEDIALOG_STANDALONE
#include "SkApplication.hpp"
#include "SkWindow.hpp"
#include "SkWidget.hpp"
#endif

#ifdef SK_HAVE_GIO
#include <gio/gio.h>
#endif

#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#if defined(__APPLE__)
#include <crt_externs.h>
#define environ (*_NSGetEnviron())
#else
extern char** environ;
#endif

namespace SkUI {

	namespace {

		typedef std::vector<tString> tVectorString;
		typedef std::function<void()> tTask;
		typedef std::deque<tTask> tQueueTask;

		enum class tOutcome {
			kChosen,
			kCancelled,
			kUnavailable    // this level does not exist here: try the next one
		};

		struct tRequest {
			tBool m_Save = false;
			tString m_Title;
			tString m_Name;         // save: the name proposed
			tString m_Extension;
			tString m_Content;      // save: the bytes to write
			tOnFileOpened m_OnOpened;
			tOnFileSaved m_OnSaved;
		};

		struct tResult {
			tBool m_Ok = false;
			tString m_Name;
			tString m_Content;
			tString m_Error;
		};

		void LogError(const tString& sText) {
#ifdef SK_FILEDIALOG_STANDALONE
			std::fprintf(stderr, "%s", sText.c_str());
#else
			tApplication::ConsoleError(sText);
#endif
		}

		tString FileNameOf(const tString& sPath) {
			size_t wSlash = sPath.find_last_of('/');
			return (wSlash == tString::npos) ? sPath : sPath.substr(wSlash + 1);
		}

		// Adds the extension to a name that has none. A name with another
		// extension is the choice of the user and stays.
		tString WithExtension(const tString& sPath, const tString& sExtension) {
			if (sExtension.empty() || (FileNameOf(sPath).find('.') != tString::npos)) {
				return sPath;
			}
			return sPath + "." + sExtension;
		}

		// "XML files (*.xml)"
		tString FilterLabel(const tString& sExtension) {
			tString wUpper = sExtension;
			for (char& wChar : wUpper) {
				if ((wChar >= 'a') && (wChar <= 'z')) {
					wChar = static_cast<char>(wChar - 'a' + 'A');
				}
			}
			return wUpper + " files (*." + sExtension + ")";
		}

		// ---- Level 2: zenity and kdialog ------------------------------------

		// Runs a program and collects what it writes on stdout. False when the
		// program cannot start (not installed).
		tBool RunTool(const tVectorString& sArgs, int& sExit, tString& sOutput) {
			std::vector<char*> wArgv;
			for (const tString& wArg : sArgs) {
				wArgv.push_back(const_cast<char*>(wArg.c_str()));
			}
			wArgv.push_back(nullptr);

			int wPipe[2];
			if (pipe(wPipe) != 0) {
				return false;
			}
			posix_spawn_file_actions_t wActions;
			posix_spawn_file_actions_init(&wActions);
			posix_spawn_file_actions_adddup2(&wActions, wPipe[1], STDOUT_FILENO);
			posix_spawn_file_actions_addclose(&wActions, wPipe[0]);
			posix_spawn_file_actions_addclose(&wActions, wPipe[1]);
			posix_spawn_file_actions_addopen(&wActions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
			posix_spawn_file_actions_addopen(&wActions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
			pid_t wPid = 0;
			int wError = posix_spawnp(&wPid, wArgv[0], &wActions, nullptr, wArgv.data(), environ);
			posix_spawn_file_actions_destroy(&wActions);
			close(wPipe[1]);
			if (wError != 0) {
				close(wPipe[0]);
				return false;
			}
			char wBuffer[4096];
			for (;;) {
				ssize_t wCount = read(wPipe[0], wBuffer, sizeof(wBuffer));
				if (wCount > 0) {
					sOutput.append(wBuffer, static_cast<size_t>(wCount));
				} else if ((wCount < 0) && (errno == EINTR)) {
					continue;
				} else {
					break;
				}
			}
			close(wPipe[0]);
			int wStatus = 0;
			while ((waitpid(wPid, &wStatus, 0) < 0) && (errno == EINTR)) {
			}
			sExit = WIFEXITED(wStatus) ? WEXITSTATUS(wStatus) : -1;
			return true;
		}

		tVectorString ZenityArgs(const tRequest& sRequest) {
			tVectorString wArgs = { "zenity", "--file-selection" };
			if (!sRequest.m_Title.empty()) {
				wArgs.push_back("--title=" + sRequest.m_Title);
			}
			if (sRequest.m_Save) {
				wArgs.push_back("--save");
				wArgs.push_back("--confirm-overwrite");
				if (!sRequest.m_Name.empty()) {
					wArgs.push_back("--filename=" + sRequest.m_Name);
				}
			}
			if (!sRequest.m_Extension.empty()) {
				wArgs.push_back("--file-filter=" + FilterLabel(sRequest.m_Extension) + " | *." + sRequest.m_Extension);
				wArgs.push_back("--file-filter=All files | *");
			}
			return wArgs;
		}

		tVectorString KdialogArgs(const tRequest& sRequest) {
			tVectorString wArgs = { "kdialog" };
			if (!sRequest.m_Title.empty()) {
				wArgs.push_back("--title");
				wArgs.push_back(sRequest.m_Title);
			}
			wArgs.push_back(sRequest.m_Save ? "--getsavefilename" : "--getopenfilename");
			// The start: the proposed name (save) or the current folder (open).
			wArgs.push_back(sRequest.m_Save && !sRequest.m_Name.empty() ? sRequest.m_Name : tString("."));
			if (!sRequest.m_Extension.empty()) {
				wArgs.push_back("*." + sRequest.m_Extension + "|" + FilterLabel(sRequest.m_Extension) + "\n*|All files");
			}
			return wArgs;
		}

		tBool PreferKde() {
			const char* wDesktop = std::getenv("XDG_CURRENT_DESKTOP");
			return (wDesktop != nullptr) && (tString(wDesktop).find("KDE") != tString::npos);
		}

		tOutcome PickWithTool(const tVectorString& sArgs, tString& sPath) {
			int wExit = 0;
			tString wOutput;
			if (!RunTool(sArgs, wExit, wOutput)) {
				return tOutcome::kUnavailable;
			}
			// Both tools exit 0 with the path and 1 when the user cancels.
			while (!wOutput.empty() && ((wOutput.back() == '\n') || (wOutput.back() == '\r'))) {
				wOutput.pop_back();
			}
			if ((wExit != 0) || wOutput.empty()) {
				return tOutcome::kCancelled;
			}
			sPath = wOutput;
			return tOutcome::kChosen;
		}

		tOutcome PickWithTools(const tRequest& sRequest, tString& sPath) {
			tVectorString wZenity = ZenityArgs(sRequest);
			tVectorString wKdialog = KdialogArgs(sRequest);
			const tVectorString& wFirst = PreferKde() ? wKdialog : wZenity;
			const tVectorString& wSecond = PreferKde() ? wZenity : wKdialog;
			tOutcome wOutcome = PickWithTool(wFirst, sPath);
			if (wOutcome == tOutcome::kUnavailable) {
				wOutcome = PickWithTool(wSecond, sPath);
			}
			return wOutcome;
		}

		// ---- Level 1: the portal -------------------------------------------
#ifdef SK_HAVE_GIO

		struct tPortalState {
			GMainLoop* m_Loop = nullptr;
			guint m_Code = 2;           // 0 chosen, 1 cancelled, 2 other
			tString m_Path;
		};

		// The Response signal of the request: (u response, a{sv} results).
		void OnPortalResponse(GDBusConnection*, const gchar*, const gchar*, const gchar*, const gchar*, GVariant* sParameters, gpointer sData) {
			tPortalState* wState = static_cast<tPortalState*>(sData);
			guint wCode = 2;
			GVariant* wResults = nullptr;
			g_variant_get(sParameters, "(u@a{sv})", &wCode, &wResults);
			wState->m_Code = wCode;
			if (wResults != nullptr) {
				gchar** wUris = nullptr;
				if (g_variant_lookup(wResults, "uris", "^as", &wUris) && (wUris != nullptr)) {
					if (wUris[0] != nullptr) {
						gchar* wFile = g_filename_from_uri(wUris[0], nullptr, nullptr);
						if (wFile != nullptr) {
							wState->m_Path = wFile;
							g_free(wFile);
						}
					}
					g_strfreev(wUris);
				}
				g_variant_unref(wResults);
			}
			g_main_loop_quit(wState->m_Loop);
		}

		// a(sa(us)): the filters of the portal, with a pattern each.
		GVariant* PortalFilters(const tString& sExtension) {
			GVariantBuilder wFilters;
			g_variant_builder_init(&wFilters, G_VARIANT_TYPE("a(sa(us))"));
			g_variant_builder_open(&wFilters, G_VARIANT_TYPE("(sa(us))"));
			g_variant_builder_add(&wFilters, "s", FilterLabel(sExtension).c_str());
			g_variant_builder_open(&wFilters, G_VARIANT_TYPE("a(us)"));
			g_variant_builder_add(&wFilters, "(us)", 0u, ("*." + sExtension).c_str());
			g_variant_builder_close(&wFilters);
			g_variant_builder_close(&wFilters);
			g_variant_builder_open(&wFilters, G_VARIANT_TYPE("(sa(us))"));
			g_variant_builder_add(&wFilters, "s", "All files");
			g_variant_builder_open(&wFilters, G_VARIANT_TYPE("a(us)"));
			g_variant_builder_add(&wFilters, "(us)", 0u, "*");
			g_variant_builder_close(&wFilters);
			g_variant_builder_close(&wFilters);
			return g_variant_builder_end(&wFilters);
		}

		// Runs on the thread default context of the caller.
		tOutcome RunPortal(const tRequest& sRequest, GMainContext* sContext, tString& sPath) {
			GError* wError = nullptr;
			GDBusConnection* wConnection = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &wError);
			if (wConnection == nullptr) {
				g_clear_error(&wError);
				return tOutcome::kUnavailable;
			}

			// The portal names the request after our unique name and the token we
			// give: subscribe to that path before the call, so no answer is missed.
			static std::atomic<int> sCounter(0);
			tString wSender = g_dbus_connection_get_unique_name(wConnection);
			tString wClean;
			for (char wChar : wSender) {
				if (wChar == '.') {
					wClean += '_';
				} else if (wChar != ':') {
					wClean += wChar;
				}
			}
			tString wToken = "sker" + std::to_string(++sCounter);
			tString wRequestPath = "/org/freedesktop/portal/desktop/request/" + wClean + "/" + wToken;

			tPortalState wState;
			wState.m_Loop = g_main_loop_new(sContext, FALSE);
			guint wSubscription = g_dbus_connection_signal_subscribe(wConnection,
				"org.freedesktop.portal.Desktop", "org.freedesktop.portal.Request", "Response",
				wRequestPath.c_str(), nullptr, G_DBUS_SIGNAL_FLAGS_NONE, OnPortalResponse, &wState, nullptr);

			GVariantBuilder wOptions;
			g_variant_builder_init(&wOptions, G_VARIANT_TYPE("a{sv}"));
			g_variant_builder_add(&wOptions, "{sv}", "handle_token", g_variant_new_string(wToken.c_str()));
			if (!sRequest.m_Extension.empty()) {
				g_variant_builder_add(&wOptions, "{sv}", "filters", PortalFilters(sRequest.m_Extension));
			}
			if (sRequest.m_Save && !sRequest.m_Name.empty()) {
				g_variant_builder_add(&wOptions, "{sv}", "current_name", g_variant_new_string(sRequest.m_Name.c_str()));
			}
			// An empty parent window: the dialog is not attached to ours.
			GVariant* wReply = g_dbus_connection_call_sync(wConnection,
				"org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop", "org.freedesktop.portal.FileChooser",
				sRequest.m_Save ? "SaveFile" : "OpenFile",
				g_variant_new("(ssa{sv})", "", sRequest.m_Title.c_str(), &wOptions),
				G_VARIANT_TYPE("(o)"), G_DBUS_CALL_FLAGS_NONE, -1, nullptr, &wError);

			tOutcome wOutcome = tOutcome::kUnavailable;
			if (wReply == nullptr) {
				// No portal on this session, or none for this desktop.
				g_clear_error(&wError);
			} else {
				g_variant_unref(wReply);
				g_main_loop_run(wState.m_Loop);
				if ((wState.m_Code == 0) && !wState.m_Path.empty()) {
					sPath = wState.m_Path;
					wOutcome = tOutcome::kChosen;
				} else {
					wOutcome = tOutcome::kCancelled;
				}
			}
			g_dbus_connection_signal_unsubscribe(wConnection, wSubscription);
			g_main_loop_unref(wState.m_Loop);
			g_object_unref(wConnection);
			return wOutcome;
		}

		tOutcome PickWithPortal(const tRequest& sRequest, tString& sPath) {
			// A context of its own: the worker thread has no main loop.
			GMainContext* wContext = g_main_context_new();
			g_main_context_push_thread_default(wContext);
			tOutcome wOutcome = RunPortal(sRequest, wContext, sPath);
			g_main_context_pop_thread_default(wContext);
			g_main_context_unref(wContext);
			return wOutcome;
		}

#endif

		// ---- The request: choose, then read or write ------------------------

		// Runs in the worker thread. Never touches the window.
		tResult Work(const tRequest& sRequest) {
			tResult wResult;
			tString wPath;
			tOutcome wOutcome = tOutcome::kUnavailable;
#ifdef SK_HAVE_GIO
			wOutcome = PickWithPortal(sRequest, wPath);
#endif
			if (wOutcome == tOutcome::kUnavailable) {
				wOutcome = PickWithTools(sRequest, wPath);
			}
			if (wOutcome == tOutcome::kUnavailable) {
				wResult.m_Error = "SkFileDialog: no file dialog found. Install xdg-desktop-portal, zenity or kdialog.\n";
				return wResult;
			}
			if (wOutcome == tOutcome::kCancelled) {
				return wResult;
			}

			if (sRequest.m_Save) {
				wPath = WithExtension(wPath, sRequest.m_Extension);
				std::ofstream wFile(wPath, std::ios::binary | std::ios::trunc);
				if (wFile.is_open()) {
					wFile.write(sRequest.m_Content.data(), static_cast<std::streamsize>(sRequest.m_Content.size()));
					wFile.close();
					wResult.m_Ok = !wFile.fail();
				}
				if (!wResult.m_Ok) {
					wResult.m_Error = "SkFileDialog: cannot write " + wPath + "\n";
				}
			} else {
				std::ifstream wFile(wPath, std::ios::binary);
				if (wFile.is_open()) {
					wResult.m_Content.assign(std::istreambuf_iterator<char>(wFile), std::istreambuf_iterator<char>());
					wResult.m_Ok = !wFile.bad();
				}
				if (!wResult.m_Ok) {
					wResult.m_Content.clear();
					wResult.m_Error = "SkFileDialog: cannot read " + wPath + "\n";
				}
			}
			if (wResult.m_Ok) {
				wResult.m_Name = FileNameOf(wPath);
			}
			return wResult;
		}

		// Calls the right sDone. Always on the delivery side (main thread).
		void Finish(const std::shared_ptr<tRequest>& sRequest, const tResult& sResult) {
			if (!sResult.m_Error.empty()) {
				LogError(sResult.m_Error);
			}
			if (sRequest->m_Save) {
				if (sRequest->m_OnSaved) {
					sRequest->m_OnSaved(sResult.m_Ok, sResult.m_Name);
				}
			} else if (sRequest->m_OnOpened) {
				sRequest->m_OnOpened(sResult.m_Ok, sResult.m_Name, sResult.m_Content);
			}
		}

#ifdef SK_FILEDIALOG_STANDALONE

		// Test build: no window. The worker thread delivers by itself.
		void Launch(const std::shared_ptr<tRequest>& sRequest) {
			std::thread([sRequest]() {
				Finish(sRequest, Work(*sRequest));
			}).detach();
		}

#else

		std::mutex g_QueueMutex;
		tQueueTask g_Queue;
		// Requests that did not deliver yet. Main thread only.
		int g_Pending = 0;

		// A widget outside the tree, only for its timer. The window polls it from
		// onIdle and it hands the finished requests to their sDone.
		class tDialogPump : public tWidget {
		public:
			void onTimer() override {
				tQueueTask wTasks;
				{
					std::lock_guard<std::mutex> wLock(g_QueueMutex);
					wTasks.swap(g_Queue);
				}
				// A task may start a new dialog: g_Pending is read after them.
				for (tTask& wTask : wTasks) {
					wTask();
				}
				if (g_Pending == 0) {
					tWindow* wWindow = tWindow::Instance();
					if (wWindow != nullptr) {
						wWindow->DeleteTimer(this);
					}
				}
			}
		};

		tDialogPump* Pump() {
			// Lives as long as the process: a timer may still point to it at exit.
			static tDialogPump* sPump = new tDialogPump();
			return sPump;
		}

		void Launch(const std::shared_ptr<tRequest>& sRequest) {
			tWindow* wWindow = tWindow::Instance();
			if (wWindow == nullptr) {
				tResult wNone;
				wNone.m_Error = "SkFileDialog: no window\n";
				Finish(sRequest, wNone);
				return;
			}
			g_Pending++;
			wWindow->AddTimer(Pump(), tDuration(0.05));
			std::thread([sRequest]() {
				tResult wResult = Work(*sRequest);
				std::lock_guard<std::mutex> wLock(g_QueueMutex);
				g_Queue.push_back([sRequest, wResult]() {
					g_Pending--;
					Finish(sRequest, wResult);
				});
			}).detach();
		}

#endif

	}

	void OpenFileDialog(const tString& sTitle, const tString& sExtension, tOnFileOpened sDone) {
		if (!sDone) {
			return;
		}
		std::shared_ptr<tRequest> wRequest = std::make_shared<tRequest>();
		wRequest->m_Save = false;
		wRequest->m_Title = sTitle;
		wRequest->m_Extension = sExtension;
		wRequest->m_OnOpened = sDone;
		Launch(wRequest);
	}

	void SaveFileDialog(const tString& sTitle, const tString& sName, const tString& sExtension, const tString& sContent, tOnFileSaved sDone) {
		if (!sDone) {
			return;
		}
		std::shared_ptr<tRequest> wRequest = std::make_shared<tRequest>();
		wRequest->m_Save = true;
		wRequest->m_Title = sTitle;
		wRequest->m_Name = sName;
		wRequest->m_Extension = sExtension;
		wRequest->m_Content = sContent;
		wRequest->m_OnSaved = sDone;
		Launch(wRequest);
	}

}

#endif
