/*
    This file is part of Thunder Next.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include <os/nativedragdrop.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

/*!
    Dispatches a drag-and-drop \a event at the specified \a x and \a y coordinates.
    Returns true if the event was accepted; otherwise returns false.
 */
bool NativeDragDrop::dispatch(int32_t x, int32_t y, NativeDragEvent event) {
    if(!m_active || !m_callback) {
        return false;
    }
    const bool accepted = m_callback(m_context, x, y, event);
    if(event == NativeDragDropEvent) {
        m_dropAccepted = accepted;
    }
    return accepted;
}

/*!
    Returns the current drag operation.
 */
NativeDragOperation NativeDragDrop::operation() const {
    return m_operation;
}

/*!
    Returns true if a drag operation is active; otherwise returns false.
 */
bool NativeDragDrop::active() const {
    return m_active;
}

/*!
    Returns true if a native drag session has been started; otherwise returns false.
 */
bool NativeDragDrop::sessionStarted() const {
    return m_sessionStarted;
}

/*!
    Finishes the current drag operation.
 */
void NativeDragDrop::finish() {
    m_active = false;
}

#if defined(_WIN32)
#include <windows.h>
#include <ole2.h>

#include <new>

namespace {
    CLIPFORMAT internalDragFormat() {
        static const CLIPFORMAT format = static_cast<CLIPFORMAT>(
                    RegisterClipboardFormatW(L"ThunderEngine.InternalDrag"));
        return format;
    }

    class InternalFormatEnumerator : public IEnumFORMATETC {
    public:
        explicit InternalFormatEnumerator(const FORMATETC &format) :
                m_format(format),
                m_references(1),
                m_index(0) {
            m_format.ptd = nullptr;
        }

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
            if(!object) {
                return E_POINTER;
            }
            *object = nullptr;
            if(iid == IID_IUnknown || iid == IID_IEnumFORMATETC) {
                *object = static_cast<IEnumFORMATETC *>(this);
                AddRef();
                return S_OK;
            }
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override {
            return ++m_references;
        }

        ULONG STDMETHODCALLTYPE Release() override {
            const ULONG references = --m_references;
            if(references == 0) {
                delete this;
            }
            return references;
        }

        HRESULT STDMETHODCALLTYPE Next(ULONG count, FORMATETC *formats, ULONG *fetched) override {
            if(!formats || (count != 1 && !fetched)) {
                return E_INVALIDARG;
            }
            ULONG copied = 0;
            if(m_index == 0 && count > 0) {
                formats[0] = m_format;
                formats[0].ptd = nullptr;
                m_index = 1;
                copied = 1;
            }
            if(fetched) {
                *fetched = copied;
            }
            return copied == count ? S_OK : S_FALSE;
        }

        HRESULT STDMETHODCALLTYPE Skip(ULONG count) override {
            if(count == 0) {
                return S_OK;
            }
            if(m_index == 0) {
                m_index = 1;
                return count == 1 ? S_OK : S_FALSE;
            }
            return S_FALSE;
        }

        HRESULT STDMETHODCALLTYPE Reset() override {
            m_index = 0;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE Clone(IEnumFORMATETC **enumerator) override {
            if(!enumerator) {
                return E_POINTER;
            }
            InternalFormatEnumerator *clone = new(std::nothrow) InternalFormatEnumerator(m_format);
            if(!clone) {
                *enumerator = nullptr;
                return E_OUTOFMEMORY;
            }
            clone->m_index = m_index;
            *enumerator = clone;
            return S_OK;
        }

    private:
        FORMATETC m_format;
        ULONG m_references;
        ULONG m_index;
    };

    class InternalDragDataObject : public IDataObject {
    public:
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
            if(!object) {
                return E_POINTER;
            }
            *object = nullptr;
            if(iid == IID_IUnknown || iid == IID_IDataObject) {
                *object = static_cast<IDataObject *>(this);
                AddRef();
                return S_OK;
            }
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override {
            return ++m_references;
        }

        ULONG STDMETHODCALLTYPE Release() override {
            const ULONG references = --m_references;
            if(references == 0) {
                delete this;
            }
            return references;
        }

        HRESULT STDMETHODCALLTYPE GetData(FORMATETC *format, STGMEDIUM *medium) override {
            if(!format || !medium || QueryGetData(format) != S_OK) {
                return DV_E_FORMATETC;
            }
            HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, sizeof(wchar_t));
            if(!data) {
                return E_OUTOFMEMORY;
            }
            wchar_t *text = static_cast<wchar_t *>(GlobalLock(data));
            if(!text) {
                GlobalFree(data);
                return E_OUTOFMEMORY;
            }
            *text = L'\0';
            GlobalUnlock(data);
            medium->tymed = TYMED_HGLOBAL;
            medium->hGlobal = data;
            medium->pUnkForRelease = nullptr;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetDataHere(FORMATETC *, STGMEDIUM *) override {
            return DATA_E_FORMATETC;
        }

        HRESULT STDMETHODCALLTYPE QueryGetData(FORMATETC *format) override {
            if(!format || format->cfFormat != internalDragFormat() ||
               (format->tymed & TYMED_HGLOBAL) == 0 || format->dwAspect != DVASPECT_CONTENT ||
               format->lindex != -1) {
                return DV_E_FORMATETC;
            }
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetCanonicalFormatEtc(FORMATETC *format, FORMATETC *canonical) override {
            if(!format || !canonical) {
                return E_POINTER;
            }
            *canonical = *format;
            canonical->ptd = nullptr;
            return DATA_S_SAMEFORMATETC;
        }

        HRESULT STDMETHODCALLTYPE SetData(FORMATETC *, STGMEDIUM *, BOOL) override {
            return E_NOTIMPL;
        }

        HRESULT STDMETHODCALLTYPE EnumFormatEtc(DWORD direction, IEnumFORMATETC **enumerator) override {
            if(!enumerator) {
                return E_POINTER;
            }
            *enumerator = nullptr;
            if(direction != DATADIR_GET) {
                return E_NOTIMPL;
            }
            FORMATETC format = {internalDragFormat(), nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
            *enumerator = new(std::nothrow) InternalFormatEnumerator(format);
            return *enumerator ? S_OK : E_OUTOFMEMORY;
        }

        HRESULT STDMETHODCALLTYPE DAdvise(FORMATETC *, DWORD, IAdviseSink *, DWORD *) override {
            return OLE_E_ADVISENOTSUPPORTED;
        }

        HRESULT STDMETHODCALLTYPE DUnadvise(DWORD) override {
            return OLE_E_ADVISENOTSUPPORTED;
        }

        HRESULT STDMETHODCALLTYPE EnumDAdvise(IEnumSTATDATA **enumerator) override {
            if(enumerator) {
                *enumerator = nullptr;
            }
            return OLE_E_ADVISENOTSUPPORTED;
        }

    private:
        ULONG m_references = 1;
    };

    class InternalDragSource : public IDropSource {
    public:
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
            if(!object) {
                return E_POINTER;
            }
            *object = nullptr;
            if(iid == IID_IUnknown || iid == IID_IDropSource) {
                *object = static_cast<IDropSource *>(this);
                AddRef();
                return S_OK;
            }
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() override {
            return ++m_references;
        }

        ULONG STDMETHODCALLTYPE Release() override {
            const ULONG references = --m_references;
            if(references == 0) {
                delete this;
            }
            return references;
        }

        HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL escapePressed, DWORD keyState) override {
            if(escapePressed || (keyState & MK_RBUTTON) != 0) {
                return DRAGDROP_S_CANCEL;
            }
            return (keyState & MK_LBUTTON) ? S_OK : DRAGDROP_S_DROP;
        }

        HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD) override {
            return DRAGDROP_S_USEDEFAULTCURSORS;
        }

    private:
        ULONG m_references = 1;
    };
}

class NativeDropTarget : public IDropTarget {
public:
    explicit NativeDropTarget(NativeDragDrop *owner) :
            m_owner(owner),
            m_references(1) {
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
        if(!object) {
            return E_POINTER;
        }
        *object = nullptr;
        if(iid == IID_IUnknown || iid == IID_IDropTarget) {
            *object = static_cast<IDropTarget *>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++m_references;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG references = --m_references;
        if(references == 0) {
            delete this;
        }
        return references;
    }

    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *, DWORD, POINTL point, DWORD *effect) override {
        return update(point, NativeDragMove, effect);
    }

    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL point, DWORD *effect) override {
        return update(point, NativeDragMove, effect);
    }

    HRESULT STDMETHODCALLTYPE DragLeave() override {
        if(m_owner) {
            m_owner->dispatch(-1, -1, NativeDragLeave);
        }
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Drop(IDataObject *, DWORD, POINTL point, DWORD *effect) override {
        return update(point, NativeDragDropEvent, effect);
    }

private:
    HRESULT update(POINTL point, NativeDragEvent event, DWORD *effect) {
        if(!effect) {
            return E_POINTER;
        }
        const DWORD allowedEffects = *effect;
        *effect = DROPEFFECT_NONE;
        const DWORD operationEffect = m_owner && m_owner->m_operation == NativeDragCopyOperation ?
                    DROPEFFECT_COPY : DROPEFFECT_MOVE;
        if((allowedEffects & operationEffect) == 0 ||
           !m_owner || !m_owner->m_active || !m_owner->m_callback) {
            return S_OK;
        }

        HWND window = reinterpret_cast<HWND>(m_owner->m_window);
        POINT clientPoint = {point.x, point.y};
        if(!ScreenToClient(window, &clientPoint)) {
            return HRESULT_FROM_WIN32(GetLastError());
        }
        RECT clientRect;
        if(!GetClientRect(window, &clientRect)) {
            return HRESULT_FROM_WIN32(GetLastError());
        }
        if(clientRect.right <= 0 || clientRect.bottom <= 0) {
            return E_FAIL;
        }
        const int32_t x = static_cast<int32_t>(
                    static_cast<int64_t>(clientPoint.x) * m_owner->m_width / clientRect.right);
        const int32_t y = m_owner->m_height - static_cast<int32_t>(
                    static_cast<int64_t>(clientPoint.y) * m_owner->m_height / clientRect.bottom);
        if(m_owner->dispatch(x, y, event)) {
            *effect = operationEffect;
        }
        return S_OK;
    }

    NativeDragDrop *m_owner;
    ULONG m_references;
};

/*!
    Begins a native drag session.
    The \a event parameter is platform-specific.
 */
void NativeDragDrop::beginNativeSession(void *) {
}

/*!
    Sets the native \a window for drag-and-drop operations.
    The \a display parameter is platform-specific and may be nullptr.
    Returns true if the window was set successfully; otherwise returns false.
 */
bool NativeDragDrop::setNativeWindow(std::uintptr_t window, void *) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if(window == 0) {
        if(m_window != 0 && m_dropTarget) {
            RevokeDragDrop(reinterpret_cast<HWND>(m_window));
            static_cast<NativeDropTarget *>(m_dropTarget)->Release();
            m_dropTarget = nullptr;
        }
        m_window = 0;
        if(m_oleInitialized) {
            OleUninitialize();
            m_oleInitialized = false;
        }
        return true;
    }
    if(m_window != 0) {
        return m_window == window;
    }

    const HRESULT initResult = OleInitialize(nullptr);
    if(FAILED(initResult)) {
        return false;
    }
    m_oleInitialized = true;
    m_window = window;
    return true;
}

/*!
    Starts a native drag-and-drop operation.
    Returns the result of the drag operation.
 */
NativeDragResult NativeDragDrop::start(int32_t width, int32_t height,
                                       NativeDragCallback callback, void *context,
                                       NativeDragOperation operation) {
    if(!m_window || !callback || m_active || width <= 0 || height <= 0) {
        return NativeDragNotStarted;
    }

    if(internalDragFormat() == 0) {
        return NativeDragNotStarted;
    }

    NativeDropTarget *target = new(std::nothrow) NativeDropTarget(this);
    if(!target) {
        return NativeDragNotStarted;
    }
    const HRESULT registerResult = RegisterDragDrop(reinterpret_cast<HWND>(m_window), target);
    if(FAILED(registerResult)) {
        target->Release();
        return NativeDragNotStarted;
    }

    InternalDragDataObject *data = new(std::nothrow) InternalDragDataObject;
    InternalDragSource *source = new(std::nothrow) InternalDragSource;
    if(!data || !source) {
        if(data) {
            data->Release();
        }
        if(source) {
            source->Release();
        }
        RevokeDragDrop(reinterpret_cast<HWND>(m_window));
        target->Release();
        return NativeDragNotStarted;
    }
    m_width = width;
    m_height = height;
    m_callback = callback;
    m_context = context;
    m_operation = operation;
    m_active = true;
    m_dropAccepted = false;
    m_dropTarget = target;

    const DWORD sourceEffect = operation == NativeDragCopyOperation ? DROPEFFECT_COPY : DROPEFFECT_MOVE;
    DWORD effect = sourceEffect;
    const HRESULT result = DoDragDrop(data, source, sourceEffect, &effect);

    m_active = false;
    m_callback = nullptr;
    m_context = nullptr;
    const bool dropAccepted = m_dropAccepted;
    m_dropAccepted = false;
    RevokeDragDrop(reinterpret_cast<HWND>(m_window));
    target->Release();
    m_dropTarget = nullptr;
    data->Release();
    source->Release();

    if(result == DRAGDROP_S_DROP && (effect & sourceEffect) != 0 && dropAccepted) {
        return NativeDragDropped;
    }
    if(result == DRAGDROP_S_CANCEL || result == DRAGDROP_S_DROP) {
        return NativeDragCancelled;
    }
    return NativeDragNotStarted;
}

/*!
    \class NativeDragDrop
    \brief The NativeDragDrop class provides native drag-and-drop support.
    \since Next 1.0
    \inmodule OS

    NativeDragDrop provides a platform-independent interface for
    initiating and managing native drag-and-drop operations.
 */
/*!
    Constructs a native drag-and-drop object.
 */
NativeDragDrop::NativeDragDrop() :
        m_window(0),
        m_display(nullptr),
        m_width(0),
        m_height(0),
        m_dropTarget(nullptr),
        m_callback(nullptr),
        m_context(nullptr),
        m_operation(NativeDragMoveOperation),
        m_active(false),
        m_sessionStarted(false),
        m_sessionFailed(false),
        m_oleInitialized(false),
        m_dropAccepted(false) {
}

/*!
    Destroys the native drag-and-drop object.
 */
NativeDragDrop::~NativeDragDrop() {
    setNativeWindow(0);
}

#elif defined(__linux__)

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/Xcursor/Xcursor.h>

#include <chrono>
#include <thread>

NativeDragDrop::NativeDragDrop() :
        m_window(0),
        m_display(nullptr),
        m_width(0),
        m_height(0),
        m_dropTarget(nullptr),
        m_callback(nullptr),
        m_context(nullptr),
        m_operation(NativeDragMoveOperation),
        m_active(false),
        m_sessionStarted(false),
        m_sessionFailed(false),
        m_oleInitialized(false),
        m_dropAccepted(false) {
}

NativeDragDrop::~NativeDragDrop() {
    setNativeWindow(0);
}

bool NativeDragDrop::setNativeWindow(std::uintptr_t window, void *display) {
    if(window == 0) {
        m_window = 0;
        m_display = nullptr;
        return true;
    }
    if(m_window != 0) {
        return m_window == window && m_display == display;
    }
    if(!display) {
        return false;
    }
    m_window = window;
    m_display = display;
    return true;
}

void NativeDragDrop::beginNativeSession(void *) {
}

NativeDragResult NativeDragDrop::start(int32_t width, int32_t height,
                                       NativeDragCallback callback, void *context,
                                       NativeDragOperation operation) {
    Display *display = static_cast<Display *>(m_display);
    const ::Window window = static_cast<::Window>(m_window);
    if(!display || !window || !callback || m_active || width <= 0 || height <= 0) {
        return NativeDragNotStarted;
    }

    const char *operationCursorName = operation == NativeDragCopyOperation ? "dnd-copy" : "dnd-move";
    Cursor operationCursor = XcursorLibraryLoadCursor(display, operationCursorName);
    if(!operationCursor) {
        operationCursor = XcursorLibraryLoadCursor(display,
                                                   operation == NativeDragCopyOperation ? "copy" : "grabbing");
    }
    if(!operationCursor && operation == NativeDragMoveOperation) {
        operationCursor = XcursorLibraryLoadCursor(display, "move");
    }
    Cursor rejectedCursor = XcursorLibraryLoadCursor(display, "dnd-none");
    if(!rejectedCursor) {
        rejectedCursor = XcursorLibraryLoadCursor(display, "not-allowed");
    }
    const unsigned int eventMask = PointerMotionMask;
    if(XGrabPointer(display, window, False, eventMask, GrabModeAsync, GrabModeAsync,
                    None, operationCursor, CurrentTime) != GrabSuccess) {
        if(operationCursor) {
            XFreeCursor(display, operationCursor);
        }
        if(rejectedCursor) {
            XFreeCursor(display, rejectedCursor);
        }
        return NativeDragNotStarted;
    }
    if(XGrabKeyboard(display, window, False, GrabModeAsync, GrabModeAsync, CurrentTime) != GrabSuccess) {
        XUngrabPointer(display, CurrentTime);
        XFlush(display);
        if(operationCursor) {
            XFreeCursor(display, operationCursor);
        }
        if(rejectedCursor) {
            XFreeCursor(display, rejectedCursor);
        }
        return NativeDragNotStarted;
    }

    m_width = width;
    m_height = height;
    m_callback = callback;
    m_context = context;
    m_operation = operation;
    m_active = true;
    m_dropAccepted = false;

    const ::Window root = DefaultRootWindow(display);
    const KeyCode escapeKey = XKeysymToKeycode(display, XK_Escape);
    bool inside = false;
    bool accepted = false;
    bool cursorAccepted = false;
    bool cursorInitialized = false;
    int32_t previousX = -1;
    int32_t previousY = -1;
    NativeDragResult result = NativeDragCancelled;

    const auto updatePointer = [&]() {
        ::Window rootReturn = 0;
        ::Window childReturn = 0;
        int rootX = 0;
        int rootY = 0;
        int windowX = 0;
        int windowY = 0;
        unsigned int mask = 0;
        if(!XQueryPointer(display, root, &rootReturn, &childReturn, &rootX, &rootY,
                          &windowX, &windowY, &mask)) {
            return -1;
        }
        static_cast<void>(rootReturn);
        static_cast<void>(childReturn);
        static_cast<void>(windowX);
        static_cast<void>(windowY);

        int localX = 0;
        int localY = 0;
        ::Window child = 0;
        if(!XTranslateCoordinates(display, root, window, rootX, rootY,
                                  &localX, &localY, &child)) {
            return -1;
        }
        static_cast<void>(child);
        const bool overWindow = localX >= 0 && localY >= 0 &&
                                localX < width && localY < height;
        const int32_t x = localX;
        const int32_t y = height - localY;
        if(inside && !overWindow) {
            dispatch(-1, -1, NativeDragLeave);
            accepted = false;
            previousX = -1;
            previousY = -1;
        }
        inside = overWindow;
        if(inside && (x != previousX || y != previousY)) {
            previousX = x;
            previousY = y;
            accepted = dispatch(x, y, NativeDragMove);
        }
        const bool showOperationCursor = inside && accepted;
        if(!cursorInitialized || showOperationCursor != cursorAccepted) {
            const Cursor cursor = showOperationCursor ? operationCursor : rejectedCursor;
            if(cursor) {
                XChangeActivePointerGrab(display, eventMask, cursor, CurrentTime);
            }
            cursorAccepted = showOperationCursor;
            cursorInitialized = true;
        }
        if((mask & Button3Mask) != 0) {
            return -1;
        }
        return (mask & Button1Mask) != 0 ? 1 : 0;
    };

    updatePointer();
    bool finished = false;
    while(!finished) {
        XEvent event;
        while(XCheckWindowEvent(display, window, eventMask | KeyPressMask, &event)) {
            if(event.type == KeyPress && event.xkey.keycode == escapeKey) {
                result = NativeDragCancelled;
                finished = true;
                break;
            }
        }
        if(finished) {
            break;
        }

        const int pointerState = updatePointer();
        if(pointerState <= 0) {
            if(pointerState == 0 && inside) {
                result = dispatch(previousX, previousY, NativeDragDropEvent) ?
                            NativeDragDropped : NativeDragCancelled;
            } else {
                result = NativeDragCancelled;
            }
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }

    m_active = false;
    m_callback = nullptr;
    m_context = nullptr;
    XUngrabKeyboard(display, CurrentTime);
    XUngrabPointer(display, CurrentTime);
    XFlush(display);
    if(operationCursor) {
        XFreeCursor(display, operationCursor);
    }
    if(rejectedCursor) {
        XFreeCursor(display, rejectedCursor);
    }
    return result;
}

#elif !defined(__APPLE__) || TARGET_OS_IPHONE

void NativeDragDrop::beginNativeSession(void *) {
}

bool NativeDragDrop::setNativeWindow(std::uintptr_t window, void *display) {
    m_window = window;
    m_display = display;
    return true;
}

NativeDragResult NativeDragDrop::start(int32_t width, int32_t height,
                                       NativeDragCallback callback, void *context,
                                       NativeDragOperation operation) {
    static_cast<void>(width);
    static_cast<void>(height);
    static_cast<void>(callback);
    static_cast<void>(context);
    static_cast<void>(operation);
    return NativeDragNotStarted;
}

NativeDragDrop::NativeDragDrop() :
        m_window(0),
        m_display(nullptr),
        m_width(0),
        m_height(0),
        m_dropTarget(nullptr),
        m_callback(nullptr),
        m_context(nullptr),
        m_operation(NativeDragMoveOperation),
        m_active(false),
        m_sessionStarted(false),
        m_sessionFailed(false),
        m_oleInitialized(false),
        m_dropAccepted(false) {
}

NativeDragDrop::~NativeDragDrop() = default;

#endif
