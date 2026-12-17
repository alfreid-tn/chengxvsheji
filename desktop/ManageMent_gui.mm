#import <AppKit/AppKit.h>

#include "AdminData.h"
#include "AppData.h"
#include "AuthService.h"
#include "ClassInfo.h"
#include "Common.h"
#include "OperationLog.h"
#include "Student.h"
#include "UserRepository.h"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

NSString *toText(const std::string& text) {
    NSString *value = [NSString stringWithUTF8String:text.c_str()];
    return value ? value : @"";
}

std::string utf8(NSString *text) {
    const char *value = text.UTF8String;
    return value ? value : "";
}

std::string inputText(NSTextField *field) {
    return sms::trim(utf8(field.stringValue));
}

NSColor *accentColor() {
    return [NSColor colorWithSRGBRed:0.07 green:0.36 blue:0.31 alpha:1];
}

NSTextField *label(NSString *text, CGFloat size, NSFontWeight weight) {
    auto *view = [NSTextField labelWithString:text];
    view.font = [NSFont systemFontOfSize:size weight:weight];
    return view;
}

NSStackView *verticalStack(NSArray<NSView *> *views, CGFloat spacing) {
    auto *stack = [NSStackView stackViewWithViews:views];
    stack.orientation = NSUserInterfaceLayoutOrientationVertical;
    stack.alignment = NSLayoutAttributeLeading;
    stack.spacing = spacing;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    return stack;
}

void setWidth(NSView *view, CGFloat width) {
    [view.widthAnchor constraintEqualToConstant:width].active = YES;
}

NSButton *actionButton(NSString *title, id target, SEL action, bool primary = false) {
    auto *button = [NSButton buttonWithTitle:title target:target action:action];
    button.bezelStyle = NSBezelStyleRounded;
    button.controlSize = NSControlSizeLarge;
    if (primary) button.bezelColor = accentColor();
    return button;
}

}  // namespace

@interface CampusBackground : NSView
@property(nonatomic, strong) NSImage *picture;
@end

@implementation CampusBackground

- (void)drawRect:(NSRect)dirtyRect {
    [super drawRect:dirtyRect];
    [[NSColor colorWithSRGBRed:0.68 green:0.85 blue:0.92 alpha:1] setFill];
    NSRectFill(dirtyRect);
    if (!self.picture) return;

    // 只计算绘制尺寸，JPG 文件始终保留原样。
    const NSSize imageSize = self.picture.size;
    const NSRect window = self.bounds;
    const CGFloat scale = std::max(NSWidth(window) / imageSize.width,
                                   NSHeight(window) / imageSize.height);
    const CGFloat width = imageSize.width * scale;
    const CGFloat height = imageSize.height * scale;
    const NSRect target = NSMakeRect(NSMidX(window) - width / 2,
                                    NSMidY(window) - height / 2, width, height);
    [NSGraphicsContext currentContext].imageInterpolation = NSImageInterpolationHigh;
    [self.picture drawInRect:target fromRect:NSZeroRect
                   operation:NSCompositingOperationSourceOver fraction:1.0];
}

@end

@interface CampusController : NSObject<NSApplicationDelegate, NSTableViewDataSource, NSTableViewDelegate> {
    NSWindow *_window;
    CampusBackground *_background;
    NSView *_card;
    NSPopUpButton *_roles;
    NSTextField *_account;
    NSSecureTextField *_password;
    NSTextField *_status;
    NSWindow *_sheet;
    NSTextField *_studentId;
    NSTextField *_studentName;
    NSPopUpButton *_studentGender;
    NSTextField *_studentYear;
    NSTextField *_studentClass;
    NSTextField *_studentPhone;
    NSTextField *_formStatus;
    std::vector<sms::Student> _rows;
    sms::User _actor;
    fs::path _directory;
    BOOL _demo;
}
@end

@implementation CampusController

- (std::string)dataFile:(const char *)name {
    return (_directory / name).string();
}

- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    auto *support = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                          inDomains:NSUserDomainMask].firstObject;
    const char *demoOverride = std::getenv("SMS_DESKTOP_DEMO");
    _directory = demoOverride && *demoOverride ? fs::path(demoOverride)
        : fs::path(support.fileSystemRepresentation) / "CampusGradeManager" / "demo-data";
    _demo = YES;

    _window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 1060, 748)
          styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                    NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
            backing:NSBackingStoreBuffered defer:NO];
    _window.title = @"学生成绩管理系统";
    _window.contentMinSize = NSMakeSize(900, 660);
    [_window center];

    _background = [[CampusBackground alloc] initWithFrame:_window.contentView.bounds];
    _background.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    NSURL *image = [NSBundle.mainBundle URLForResource:@"bk" withExtension:@"jpg"];
    if (image) _background.picture = [[NSImage alloc] initWithContentsOfURL:image];
    _window.contentView = _background;

    [self showLogin];
    try {
        if (!sms::seedDemoData(_directory)) _status.stringValue = @"演示数据初始化失败，可选择已有数据目录。";
    } catch (const std::exception& error) {
        _status.stringValue = toText(error.what());
    }
    [_window makeKeyAndOrderFront:nil];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
    return YES;
}

- (void)placeCard:(NSArray<NSView *> *)contents {
    [_card removeFromSuperview];
    _card = [[NSView alloc] init];
    _card.translatesAutoresizingMaskIntoConstraints = NO;
    _card.wantsLayer = YES;
    _card.layer.backgroundColor = [NSColor colorWithSRGBRed:1 green:0.988 blue:0.962 alpha:0.98].CGColor;
    _card.layer.cornerRadius = 18;
    _card.layer.shadowColor = [NSColor colorWithSRGBRed:0.10 green:0.20 blue:0.20 alpha:1].CGColor;
    _card.layer.shadowOpacity = 0.23;
    _card.layer.shadowRadius = 19;
    _card.layer.shadowOffset = NSMakeSize(0, -5);
    [_background addSubview:_card];

    NSStackView *stack = verticalStack(contents, 12);
    [_card addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[
        [_card.leadingAnchor constraintEqualToAnchor:_background.leadingAnchor constant:32],
        [_card.centerYAnchor constraintEqualToAnchor:_background.centerYAnchor constant:100],
        [_card.widthAnchor constraintEqualToConstant:314],
        [stack.leadingAnchor constraintEqualToAnchor:_card.leadingAnchor constant:25],
        [stack.trailingAnchor constraintEqualToAnchor:_card.trailingAnchor constant:-25],
        [stack.topAnchor constraintEqualToAnchor:_card.topAnchor constant:25],
        [stack.bottomAnchor constraintEqualToAnchor:_card.bottomAnchor constant:-25]
    ]];
}

- (NSTextField *)pageTitle {
    auto *title = label(@"学生成绩管理系统", 27, NSFontWeightBold);
    title.textColor = [NSColor colorWithSRGBRed:0.09 green:0.25 blue:0.23 alpha:1];
    title.accessibilityIdentifier = @"campus.title";
    return title;
}

- (NSTextField *)statusLabel {
    auto *view = [NSTextField wrappingLabelWithString:@""];
    view.font = [NSFont systemFontOfSize:12];
    view.textColor = [NSColor colorWithSRGBRed:0.27 green:0.33 blue:0.32 alpha:1];
    view.accessibilityIdentifier = @"campus.status";
    setWidth(view, 264);
    return view;
}

- (void)showLogin {
    _actor = {};
    _roles = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    [_roles addItemsWithTitles:@[@"学生", @"教师", @"管理员"]];
    [_roles selectItemAtIndex:2];
    _roles.accessibilityIdentifier = @"campus.role";
    setWidth(_roles, 264);

    _account = [NSTextField textFieldWithString:@""];
    _account.placeholderString = @"学号或工号";
    _account.accessibilityLabel = @"账号";
    _account.accessibilityIdentifier = @"campus.account";
    setWidth(_account, 264);
    _password = [[NSSecureTextField alloc] init];
    _password.placeholderString = @"密码";
    _password.accessibilityLabel = @"密码";
    _password.accessibilityIdentifier = @"campus.password";
    setWidth(_password, 264);

    NSButton *login = actionButton(@"登录", self, @selector(login:), true);
    setWidth(login, 264);
    login.keyEquivalent = @"\r";
    auto *choose = [NSButton buttonWithTitle:@"选择数据目录…" target:self action:@selector(chooseDirectory:)];
    choose.bezelStyle = NSBezelStyleInline;

    _status = [self statusLabel];
    _status.stringValue = _demo ? @"演示管理员  A001 / Admin123"
                               : [NSString stringWithFormat:@"数据目录  %@", toText(_directory.filename().string())];
    [self placeCard:@[[self pageTitle], label(@"选择角色", 12, NSFontWeightSemibold), _roles,
                      _account, _password, login, _status, choose]];
    [_window makeFirstResponder:_account];
}

- (void)chooseDirectory:(id)sender {
    NSOpenPanel *panel = [NSOpenPanel openPanel];
    panel.canChooseDirectories = YES;
    panel.canChooseFiles = NO;
    panel.allowsMultipleSelection = NO;
    panel.prompt = @"使用此目录";
    [panel beginSheetModalForWindow:_window completionHandler:^(NSModalResponse response) {
        if (response != NSModalResponseOK) return;
        const fs::path chosen(panel.URL.fileSystemRepresentation);
        std::error_code error;
        if (!fs::is_regular_file(chosen / "users.txt", error)) {
            self->_status.stringValue = @"请选择包含 users.txt 的项目数据目录。";
            return;
        }
        self->_directory = chosen;
        self->_demo = NO;
        [self showLogin];
    }];
}

- (void)login:(id)sender {
    const sms::Role roles[] = {sms::Role::Student, sms::Role::Teacher, sms::Role::Admin};
    const NSInteger selected = _roles.indexOfSelectedItem;
    if (selected < 0 || selected >= 3) return;
    const auto role = roles[selected];
    const auto id = inputText(_account);
    const auto password = utf8(_password.stringValue);
    _password.stringValue = @"";
    if (id.empty() || password.empty()) {
        _status.stringValue = @"请输入账号和密码。";
        return;
    }

    sms::UserRepository users([self dataFile:"users.txt"]);
    if (!users.load()) {
        _status.stringValue = @"账号文件读取失败。";
        return;
    }
    sms::AuthService auth(users, [self dataFile:"login_records.txt"]);
    const auto result = auth.login(id, password, role);
    sms::OperationLog audit([self dataFile:"logs.txt"]);
    audit.append(id, sms::roleToChinese(role), "登录", result.ok ? "成功" : "失败：" + result.message);
    if (!result.ok) {
        _status.stringValue = toText(result.message);
        [_window makeFirstResponder:_password];
        return;
    }

    _actor = result.user;
    [self showHome];
}

- (void)showHome {
    auto *account = [NSTextField wrappingLabelWithString:
        [NSString stringWithFormat:@"%@  %@", toText(sms::roleToChinese(_actor.role)), toText(_actor.name)]];
    account.font = [NSFont systemFontOfSize:14 weight:NSFontWeightMedium];
    setWidth(account, 264);
    auto *view = actionButton(@"查看学生", self, @selector(showStudents:), true);
    auto *add = actionButton(@"添加学生", self, @selector(showAddStudent:));
    auto *logout = actionButton(@"退出登录", self, @selector(logOut:));
    for (NSButton *button in @[view, add, logout]) setWidth(button, 264);
    add.enabled = _actor.role == sms::Role::Admin;
    _status = [self statusLabel];
    if (!add.enabled) _status.stringValue = @"管理员可以新增学生档案。";
    [self placeCard:@[[self pageTitle], account, view, add, logout, _status]];
}

- (void)logOut:(id)sender {
    _rows.clear();
    [self showLogin];
}

- (void)presentSheet:(NSString *)title size:(NSSize)size withStack:(NSStackView *)stack {
    _sheet = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, size.width, size.height)
                                        styleMask:NSWindowStyleMaskTitled
                                          backing:NSBackingStoreBuffered defer:NO];
    _sheet.title = title;
    _sheet.appearance = _window.appearance;
    [_sheet.contentView addSubview:stack];
    [NSLayoutConstraint activateConstraints:@[
        [stack.leadingAnchor constraintEqualToAnchor:_sheet.contentView.leadingAnchor constant:24],
        [stack.trailingAnchor constraintEqualToAnchor:_sheet.contentView.trailingAnchor constant:-24],
        [stack.topAnchor constraintEqualToAnchor:_sheet.contentView.topAnchor constant:20],
        [stack.bottomAnchor constraintLessThanOrEqualToAnchor:_sheet.contentView.bottomAnchor constant:-18]
    ]];
    [_window beginSheet:_sheet completionHandler:nil];
}

- (void)closeSheet:(id)sender {
    [_window endSheet:_sheet];
    _sheet = nil;
}

- (void)showStudents:(id)sender {
    sms::StudentRepository students([self dataFile:"students.txt"]);
    if (!students.load()) {
        _status.stringValue = @"学生档案读取失败。";
        return;
    }

    _rows.clear();
    if (_actor.role == sms::Role::Admin) {
        _rows = students.all();
    } else if (_actor.role == sms::Role::Teacher) {
        sms::ClassRepository classes([self dataFile:"classes.txt"]);
        classes.load();
        const auto scope = classes.classesOfTeacher(_actor.id);
        if (!scope.empty()) {
            for (const auto* student : students.inClasses(scope)) _rows.push_back(*student);
        }
    } else if (_actor.role == sms::Role::Student) {
        if (const auto* student = students.find(_actor.id)) _rows.push_back(*student);
    }
    sms::OperationLog audit([self dataFile:"logs.txt"]);
    audit.append(_actor.id, sms::roleToChinese(_actor.role), "查看学生列表",
                 std::to_string(_rows.size()) + " 条");

    auto *table = [[NSTableView alloc] init];
    table.accessibilityIdentifier = @"campus.students";
    table.usesAlternatingRowBackgroundColors = YES;
    table.rowSizeStyle = NSTableViewRowSizeStyleMedium;
    NSArray<NSString *> *titles = @[@"学号", @"姓名", @"性别", @"年级", @"班级", @"联系方式"];
    const CGFloat widths[] = {86, 115, 60, 89, 96, 147};
    for (NSUInteger i = 0; i < titles.count; ++i) {
        auto *column = [[NSTableColumn alloc] initWithIdentifier:[@(i) stringValue]];
        column.title = titles[i];
        column.width = widths[i];
        [table addTableColumn:column];
    }
    table.delegate = self;
    table.dataSource = self;
    auto *scroll = [[NSScrollView alloc] init];
    scroll.documentView = table;
    scroll.hasVerticalScroller = YES;
    scroll.borderType = NSBezelBorder;
    setWidth(scroll, 625);
    [scroll.heightAnchor constraintEqualToConstant:264].active = YES;

    NSString *count = [NSString stringWithFormat:@"共 %lu 条学生档案", static_cast<unsigned long>(_rows.size())];
    auto *done = actionButton(@"关闭", self, @selector(closeSheet:), true);
    done.keyEquivalent = @"\r";
    [self presentSheet:@"查看学生" size:NSMakeSize(676, 398)
            withStack:verticalStack(@[label(count, 17, NSFontWeightSemibold), scroll, done], 13)];
}

- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    return static_cast<NSInteger>(_rows.size());
}

- (NSView *)tableView:(NSTableView *)tableView viewForTableColumn:(NSTableColumn *)column row:(NSInteger)row {
    const auto& student = _rows[row];
    const std::string* columns[] = {&student.id, &student.name, &student.gender,
                                    &student.grade, &student.classId, &student.phone};
    return label(toText(*columns[column.identifier.intValue]), 13, NSFontWeightRegular);
}

- (NSStackView *)formRow:(NSString *)title control:(NSControl *)control {
    auto *name = label(title, 13, NSFontWeightMedium);
    setWidth(name, 72);
    control.accessibilityLabel = title;
    setWidth(control, 306);
    auto *row = [NSStackView stackViewWithViews:@[name, control]];
    row.orientation = NSUserInterfaceLayoutOrientationHorizontal;
    row.alignment = NSLayoutAttributeCenterY;
    row.spacing = 12;
    return row;
}

- (void)showAddStudent:(id)sender {
    if (_actor.role != sms::Role::Admin) return;

    _studentId = [NSTextField textFieldWithString:@""];
    _studentName = [NSTextField textFieldWithString:@""];
    _studentGender = [[NSPopUpButton alloc] initWithFrame:NSZeroRect pullsDown:NO];
    [_studentGender addItemsWithTitles:@[@"女", @"男"]];
    _studentYear = [NSTextField textFieldWithString:@""];
    _studentClass = [NSTextField textFieldWithString:@""];
    _studentPhone = [NSTextField textFieldWithString:@""];
    _studentYear.placeholderString = @"例如 2026级";
    _studentClass.placeholderString = @"例如 一班，需为已有班级";
    _studentPhone.placeholderString = @"6 到 15 位数字";
    _formStatus = [NSTextField wrappingLabelWithString:@""];
    _formStatus.textColor = NSColor.systemRedColor;
    setWidth(_formStatus, 390);

    auto *save = actionButton(@"保存档案", self, @selector(saveStudent:), true);
    save.keyEquivalent = @"\r";
    auto *cancel = actionButton(@"取消", self, @selector(closeSheet:));
    cancel.keyEquivalent = @"\x1b";
    auto *actions = [NSStackView stackViewWithViews:@[save, cancel]];
    [self presentSheet:@"添加学生" size:NSMakeSize(440, 390) withStack:
        verticalStack(@[label(@"新增学生档案", 21, NSFontWeightSemibold),
            [self formRow:@"学号" control:_studentId],
            [self formRow:@"姓名" control:_studentName],
            [self formRow:@"性别" control:_studentGender],
            [self formRow:@"年级" control:_studentYear],
            [self formRow:@"班级" control:_studentClass],
            [self formRow:@"联系方式" control:_studentPhone],
            _formStatus, actions], 10)];
    [_sheet makeFirstResponder:_studentId];
}

- (void)saveStudent:(id)sender {
    const sms::Student student{inputText(_studentId), inputText(_studentName),
        utf8(_studentGender.titleOfSelectedItem), inputText(_studentYear),
        inputText(_studentClass), inputText(_studentPhone)};
    std::string error;
    if (!sms::addStudentRecord(_directory.string(), _actor, student, error)) {
        _formStatus.stringValue = toText(error);
        return;
    }

    [self closeSheet:nil];
    _status.stringValue = [NSString stringWithFormat:@"已保存 %@ 的档案。", toText(student.name)];
}

@end

int main() {
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        app.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];

        auto *menu = [[NSMenu alloc] init];
        auto *appItem = [[NSMenuItem alloc] init];
        [menu addItem:appItem];
        auto *appMenu = [[NSMenu alloc] init];
        [appMenu addItemWithTitle:@"退出学生成绩管理系统" action:@selector(terminate:) keyEquivalent:@"q"];
        appItem.submenu = appMenu;
        app.mainMenu = menu;

        auto *controller = [[CampusController alloc] init];
        app.delegate = controller;
        [app activateIgnoringOtherApps:YES];
        [app run];
    }
    return 0;
}
