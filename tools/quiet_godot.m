// (Stage 516, docs/TDD_516_QUIET_WINDOWS.md) Loaded into a Godot that a tool runs on the GPU (tools/quiet_godot.py): its
// window is made and drawn to as ever, and never put on the screen; the application is none a person can switch to
// (no Dock icon, no menu bar) and never comes to the front. The frames are the same: they are drawn to the host's own
// 1920 x 1080 viewport, and the window's layer takes them whether or not it is shown.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>

static void put(Class of, SEL what, id block) {
	Method method = class_getInstanceMethod(of, what);
	if (method != NULL) {
		class_replaceMethod(of, what, imp_implementationWithBlock(block), method_getTypeEncoding(method));
	}
}

static id<NSObject> awake; // (kept: let go, the activity ends)

__attribute__((constructor)) static void quiet(void) {
	@autoreleasepool {
		unsetenv("DYLD_INSERT_LIBRARIES"); // this process alone, none it starts
		const Class app = [NSApplication class];
		const Class window = [NSWindow class];
		const SEL set = @selector(setActivationPolicy:);
		BOOL (*const was)(id, SEL, NSApplicationActivationPolicy) = (void *)method_getImplementation(class_getInstanceMethod(app, set));
		put(app, set, ^BOOL(id self, NSApplicationActivationPolicy policy) {
			return was(self, set, NSApplicationActivationPolicyProhibited);
		});
		put(app, @selector(activateIgnoringOtherApps:), ^(id self, BOOL others) {});
		put(app, NSSelectorFromString(@"activate"), ^(id self) {}); // (macOS 14's)
		put([NSRunningApplication class], @selector(activateWithOptions:), ^BOOL(id self, NSUInteger options) {
			return NO;
		});
		// every way onto the screen, and into the Dock (the host minimizes its window while a compile ends: Stage 197)
		put(window, @selector(makeKeyAndOrderFront:), ^(id self, id sender) {});
		put(window, @selector(orderFront:), ^(id self, id sender) {});
		put(window, @selector(orderBack:), ^(id self, id sender) {});
		put(window, @selector(orderFrontRegardless), ^(id self) {});
		put(window, @selector(orderWindow:relativeTo:), ^(id self, NSWindowOrderingMode mode, NSInteger other) {});
		put(window, @selector(makeKeyWindow), ^(id self) {});
		put(window, @selector(miniaturize:), ^(id self, id sender) {});
		put(window, @selector(toggleFullScreen:), ^(id self, id sender) {});
		// drawn as if it were seen, and the process not slowed as one nobody looks at (App Nap)
		put(window, @selector(occlusionState), ^NSWindowOcclusionState(id self) {
			return NSWindowOcclusionStateVisible;
		});
		awake = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical
		                                                       reason:@"a run timed or pictured on the GPU"];
	}
}
