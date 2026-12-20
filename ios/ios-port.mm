// DCSS-Korean: iPhone/iPad support. The iOS keyboard has no Esc, Tab or
// Ctrl keys, so a bar with those keys is put above it. Ctrl is sticky: the
// next letter typed is sent as Ctrl+letter.
#import <UIKit/UIKit.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <ctype.h>

#include "ios-port.h"

static bool _ctrl_pending = false;
static UIBarButtonItem *_ctrl_item = nil;

static void _send_key(SDL_Keycode sym, SDL_Scancode scan, Uint16 mod)
{
    SDL_Event ev;
    SDL_zero(ev);
    ev.type = SDL_KEYDOWN;
    ev.key.state = SDL_PRESSED;
    ev.key.keysym.sym = sym;
    ev.key.keysym.scancode = scan;
    ev.key.keysym.mod = mod;
    SDL_PushEvent(&ev);
    ev.type = SDL_KEYUP;
    ev.key.state = SDL_RELEASED;
    SDL_PushEvent(&ev);
}

static void _show_ctrl_state()
{
    if (_ctrl_item)
        _ctrl_item.style = _ctrl_pending ? UIBarButtonItemStyleDone
                                         : UIBarButtonItemStylePlain;
}

static UIBackgroundTaskIdentifier _save_task = UIBackgroundTaskInvalid;

// Turns the next typed letter into Ctrl+letter while Ctrl is pending.
// When the app has gone to the background, iOS may end it without warning,
// so the event is turned into a quit: the game then saves and exits the same
// way it does when a desktop window is closed (the next start continues
// the saved game). A background task gives the save time to finish.
// SDL_APP_WILLENTERBACKGROUND is not used: SDL also sends it when the app
// only loses focus for a moment (Control Center, Notification Center).
static int SDLCALL _ctrl_filter(void *, SDL_Event *ev)
{
    if (ev->type == SDL_APP_DIDENTERBACKGROUND)
    {
        if (_save_task == UIBackgroundTaskInvalid)
        {
            UIApplication *app = [UIApplication sharedApplication];
            _save_task = [app beginBackgroundTaskWithExpirationHandler:^{
                [app endBackgroundTask:_save_task];
                _save_task = UIBackgroundTaskInvalid;
            }];
        }
        SDL_Event quit;
        SDL_zero(quit);
        quit.type = SDL_QUIT;
        *ev = quit;
        return 1;
    }
    if (!_ctrl_pending || ev->type != SDL_TEXTINPUT)
        return 1;
    const unsigned char c = (unsigned char) ev->text.text[0];
    if (!c || ev->text.text[1] || !isalpha(c))
        return 1;
    _ctrl_pending = false;
    dispatch_async(dispatch_get_main_queue(), ^{ _show_ctrl_state(); });
    const char low = (char) tolower(c);
    SDL_Event key;
    SDL_zero(key);
    key.type = SDL_KEYDOWN;
    key.key.state = SDL_PRESSED;
    key.key.keysym.sym = (SDL_Keycode) low;
    key.key.keysym.scancode = (SDL_Scancode) (SDL_SCANCODE_A + (low - 'a'));
    key.key.keysym.mod = KMOD_LCTRL;
    *ev = key;
    return 1;
}

@interface DCSSKeyBar : NSObject
- (void)esc:(id)sender;
- (void)tab:(id)sender;
- (void)ctrl:(id)sender;
- (void)hide:(id)sender;
@end

@implementation DCSSKeyBar
- (void)esc:(id)sender { _send_key(SDLK_ESCAPE, SDL_SCANCODE_ESCAPE, 0); }
- (void)tab:(id)sender { _send_key(SDLK_TAB, SDL_SCANCODE_TAB, 0); }
- (void)ctrl:(id)sender
{
    _ctrl_pending = !_ctrl_pending;
    _show_ctrl_state();
}
- (void)hide:(id)sender { ios_keyboard_control(0); }
@end

static DCSSKeyBar *_bar_target = nil;
static UIViewController *_sdl_vc = nil;

// Shrinks the game view so it ends at the top of the on-screen keyboard;
// SDL then sends a resize and the game lays itself out above the keyboard.
// Runs after SDL's own keyboard handler, which resets the frame.
static void _fit_above_keyboard(NSNotification *note, bool hiding)
{
    UIViewController *vc = _sdl_vc;
    if (!vc || !vc.view.window)
        return;
    UIWindow *win = vc.view.window;
    CGFloat overlap = 0;
    if (!hiding)
    {
        CGRect kb = [note.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
        kb = [win convertRect:kb fromWindow:nil];
        overlap = MAX(0, CGRectGetMaxY(win.bounds) - CGRectGetMinY(kb));
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        CGRect full = win.bounds;
        CGRect frame = CGRectMake(full.origin.x, full.origin.y, full.size.width,
                                  MAX(200, full.size.height - overlap));
        if (!CGRectEqualToRect(vc.view.frame, frame))
            vc.view.frame = frame;
    });
}

int ios_ref_display_size()
{
    SDL_DisplayMode mode;
    if (SDL_GetDesktopDisplayMode(0, &mode) != 0)
        return 480;
    return mode.w < mode.h ? mode.w : mode.h;
}

bool ios_keyboard_control(int action)
{
    const bool on = SDL_IsTextInputActive();
    if (action == 2)
        action = on ? 0 : 1;
    if (action == 1 && !on)
        SDL_StartTextInput();
    else if (action == 0 && on)
        SDL_StopTextInput();
    return SDL_IsTextInputActive();
}

void ios_setup_keyboard(SDL_Window *window)
{
    SDL_SetEventFilter(_ctrl_filter, nullptr);
    SDL_StartTextInput();

    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(window, &info))
        return;
    UIWindow *uiwin = info.info.uikit.window;
    UIViewController *vc = uiwin.rootViewController;
    UITextField *field = nil;
    @try
    {
        id f = [vc valueForKey:@"textField"];
        if ([f isKindOfClass:[UITextField class]])
            field = (UITextField *) f;
    }
    @catch (NSException *e)
    {
        field = nil;
    }
    if (!field)
        return;

    _bar_target = [DCSSKeyBar new];
    UIToolbar *bar = [[UIToolbar alloc]
                      initWithFrame:CGRectMake(0, 0, uiwin.bounds.size.width, 44)];
    UIBarButtonItem *esc = [[UIBarButtonItem alloc]
        initWithTitle:@"이스케이프" style:UIBarButtonItemStylePlain
               target:_bar_target action:@selector(esc:)];
    UIBarButtonItem *tab = [[UIBarButtonItem alloc]
        initWithTitle:@"탭" style:UIBarButtonItemStylePlain
               target:_bar_target action:@selector(tab:)];
    _ctrl_item = [[UIBarButtonItem alloc]
        initWithTitle:@"컨트롤" style:UIBarButtonItemStylePlain
               target:_bar_target action:@selector(ctrl:)];
    UIBarButtonItem *space = [[UIBarButtonItem alloc]
        initWithBarButtonSystemItem:UIBarButtonSystemItemFlexibleSpace
                             target:nil action:nil];
    UIBarButtonItem *hide = [[UIBarButtonItem alloc]
        initWithTitle:@"키보드 숨기기" style:UIBarButtonItemStylePlain
               target:_bar_target action:@selector(hide:)];
    bar.items = @[esc, tab, _ctrl_item, space, hide];
    [bar sizeToFit];
    field.inputAccessoryView = bar;
    [field reloadInputViews];

    _sdl_vc = vc;
    NSNotificationCenter *nc = [NSNotificationCenter defaultCenter];
    [nc addObserverForName:UIKeyboardWillChangeFrameNotification object:nil
                     queue:nil usingBlock:^(NSNotification *n) {
        _fit_above_keyboard(n, false);
    }];
    [nc addObserverForName:UIKeyboardWillHideNotification object:nil
                     queue:nil usingBlock:^(NSNotification *n) {
        _fit_above_keyboard(n, true);
    }];
}
