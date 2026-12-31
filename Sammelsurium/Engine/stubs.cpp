/* Headless stand-ins for windowing, fonts and dialogs. Nothing here draws. GPL-3.0-or-later. */
#include <common.hpp>
#include <context.hpp>
#include <window/Window.hpp>
#include <audio.hpp>
#include <midi.hpp>
#include <keyboard.hpp>
#include <plugin/Plugin.hpp>
#include <gamepad.hpp>
#include <app/MidiDisplay.hpp>
#include <app/AudioDisplay.hpp>
#include <app/MenuBar.hpp>
#include <app/Browser.hpp>
#include <app/TipWindow.hpp>
#include <osdialog.h>
#include <chrono>
#include <cmath>
#include <functional>
#include "CardinalCommon.hpp"
#include "stb_image_write.h"

namespace rack {
bool isMini() { return false; }
bool isStandalone() { return false; }
std::string homeDir() { return "/"; }
#ifdef DISTRHO_OS_WASM
char* patchFromURL = nullptr; char* patchRemoteURL = nullptr; char* patchStorageSlug = nullptr; void syncfs() {}
#endif
const std::string APP_NAME = "Sammelsurium";
const std::string APP_EDITION = "Free";
const std::string APP_EDITION_NAME = "Free";
const std::string APP_VERSION_MAJOR = "2";
const std::string APP_VERSION = "2.4.1";
#if defined ARCH_WIN
const std::string APP_OS = "win";
#elif defined ARCH_MAC
const std::string APP_OS = "mac";
#else
const std::string APP_OS = "lin";
#endif
const std::string API_URL = "";
Exception::Exception(const char* format, ...) { va_list a; va_start(a, format); msg = string::fV(format, a); va_end(a); }

namespace logger { std::string logPath; void init() {} void destroy() {} void log(Level, const char*, int, const char*, const char*, ...) {} bool wasTruncated() { return false; } }
namespace window {
Font::~Font() {} void Font::loadFile(const std::string&, NVGcontext*) {}
std::shared_ptr<Font> Font::load(const std::string&) { return std::make_shared<Font>(); }
Image::~Image() {} void Image::loadFile(const std::string&, NVGcontext*) {}
std::shared_ptr<Image> Image::load(const std::string&) { return std::make_shared<Image>(); }
struct Window::Internal { bool fb = false; int n = 0; };
Window::Window() { internal = new Internal; }
Window::~Window() { delete internal; }
math::Vec Window::getSize() { return {1280, 800}; }
void Window::setSize(math::Vec) {} void Window::run() {} void Window::step() {} void Window::screenshot(const std::string&) {}
void Window::screenshotModules(const std::string&, float) {} void Window::close() {} void Window::cursorLock() {} void Window::cursorUnlock() {}
bool Window::isCursorLocked() { return false; } int Window::getMods() { return 0; } void Window::setFullScreen(bool) {} bool Window::isFullScreen() { return false; }
double Window::getMonitorRefreshRate() { return 60; } double Window::getFrameTime() { return 0; } double Window::getLastFrameDuration() { return 1 / 60.; } double Window::getFrameDurationRemaining() { return 1 / 60.; }
std::shared_ptr<Font> Window::loadFont(const std::string&) { return std::make_shared<Font>(); }
std::shared_ptr<Image> Window::loadImage(const std::string&) { return std::make_shared<Image>(); }
bool& Window::fbDirtyOnSubpixelChange() { return internal->fb; } int& Window::fbCount() { return internal->n; }
void init() {} void destroy() {}
void generateScreenshot() {}
}
namespace midi {
struct InputQueue::Internal {};
InputQueue::InputQueue() { internal = new Internal; } InputQueue::~InputQueue() { delete internal; }
bool InputQueue::tryPop(Message*, int64_t) { return false; }
json_t* InputQueue::toJson() const { return nullptr; } void InputQueue::fromJson(json_t*) {}
}
namespace app {
widget::Widget* createMenuBar() { return nullptr; }
widget::Widget* browserCreate() { return nullptr; }
widget::Widget* tipWindowCreate() { return nullptr; }
}
namespace asset {
std::string configDir = "/", userDir = "/", systemDir = "/", bundlePath = "/";
std::string root = "/res";
std::string config(std::string f) { return root + "/user/" + f; }
std::string user(std::string f) { return root + "/user/" + f; }
std::string system(std::string f) { return root + "/system/" + f; }
std::string plugin(rack::plugin::Plugin* p, std::string f) { return p ? p->path + "/" + f : std::string(); }
std::string patchesPath() { return root; }
std::string pluginManifest(const std::string& d) { return root + "/" + d + "/plugin.json"; }
std::string pluginPath(const std::string& d) { return root + "/" + d; }
}
}
// dialogs: refuse
void async_dialog_filebrowser(bool, const char*, const char*, const char*, std::function<void(char*)> f) { if (f) f(nullptr); }
void async_dialog_message(const char*) {} void async_dialog_message(const char*, std::function<void()>) {}
void async_dialog_text_input(const char*, const char*, std::function<void(char*)> f) { if (f) f(nullptr); }
namespace patchUtils { void loadDialog() {} void loadPathDialog(const std::string&, bool) {} void loadSelectionDialog() {} void loadTemplate(bool) {} void loadTemplateDialog(bool) {} void revertDialog() {} void saveDialog(const std::string&) {} void saveAsDialog() {} void saveAsDialogUncompressed() {} void saveTemplateDialog() {} void appendSelectionContextMenu(rack::ui::Menu*) {} void openBrowser(const std::string&) {} }
#ifdef __EMSCRIPTEN__
#undef fopen
FILE* fopen_wasm(const char* f, const char* m) { return std::fopen(f, m); }
#endif
#ifdef ARCH_WIN
#include <windows.h>
FILE* fopen_u8(const char* f, const char* m) { return _wfopen(rack::string::UTF8toUTF16(f).c_str(), rack::string::UTF8toUTF16(m).c_str()); }
#endif
extern "C" {
double glfwGetTime(void) { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }
const char* glfwGetKeyName(int, int) { return ""; }
int glfwGetKeyScancode(int k) { return k; }
int glfwGetKey(GLFWwindow*, int) { return 0; }
int glfwGetMouseButton(GLFWwindow*, int) { return 0; }
void glfwGetCursorPos(GLFWwindow*, double* x, double* y) { if (x) *x = 0; if (y) *y = 0; }
const char* glfwGetClipboardString(GLFWwindow*) { return nullptr; }
void glfwSetClipboardString(GLFWwindow*, const char*) {}
void glfwSetCursor(GLFWwindow*, GLFWcursor*) {}
GLFWcursor* glfwCreateStandardCursor(int) { return nullptr; }
void glfwDestroyCursor(GLFWcursor*) {}
void glfwSetInputMode(GLFWwindow*, int, int) {}
int glfwGetInputMode(GLFWwindow*, int) { return 0; }
int glfwGetWindowAttrib(GLFWwindow*, int) { return 0; }
void glfwGetWindowSize(GLFWwindow*, int* w, int* h) { if (w) *w = 1280; if (h) *h = 800; }
void glfwGetFramebufferSize(GLFWwindow*, int* w, int* h) { if (w) *w = 1280; if (h) *h = 800; }
void glfwGetWindowContentScale(GLFWwindow*, float* x, float* y) { if (x) *x = 1; if (y) *y = 1; }
GLFWwindow* glfwGetCurrentContext(void) { return nullptr; }
void glfwMakeContextCurrent(GLFWwindow*) {}
}
#include "CardinalRemote.hpp"
namespace remoteUtils { void sendParamChangeToRemote(RemoteDetails*, int64_t, int, float) {} }
NVGLUframebuffer* nvgluCreateFramebuffer(NVGcontext*, int, int, int) { return nullptr; }
void nvgluBindFramebuffer(NVGLUframebuffer*) {}
void nvgluDeleteFramebuffer(NVGLUframebuffer*) {}
