# فين الكود وازاي تطبقه؟

ده كود فعلي كبداية للتطبيق الديسكتوب:
- `Program.cs`: نقطة تشغيل WinForms.
- `Forms/LoginForm.cs`: شاشة تسجيل الدخول.
- `Forms/MainForm.cs`: شاشة رئيسية فيها الموديولات المطلوبة.
- `Data/AppDb.cs`: قراءة ConnectionString وفتح اتصال SQL Server.
- `Services/AuthService.cs`: التحقق من اليوزر/الباسورد (Hash+Salt).
- `Models/AppUser.cs`: موديل المستخدم.

## خطوات التشغيل
1. افتح `src/LawSystem.Desktop/LawSystem.Desktop.csproj` في Visual Studio 2022.
2. نفّذ سكربت `database/LawSystem.sql` على SQL Server.
3. عدّل `appsettings.json` بقيمة السيرفر الصحيحة.
4. Build ثم Run.

## ازاي تكمل الشاشات بسرعة
1. أنشئ Form لكل شاشة (Customers, Cases, Employees, Courts, Expenses, Case Procedures).
2. في كل Form اعمل CRUD باستدعاء SQL من Layer `Data`.
3. اعمل جدول Permissions UI (matrix) يقرأ من `Permission` ويحفظ في `AuthorityPermission` و`UserPermission`.
4. قبل فتح أي شاشة، راجع صلاحية المستخدم الحالي من الصلاحيات الفعالة.

## مثال SQL لصلاحية شاشة العملاء
- مفتاح صلاحية مقترح: `customers.view`
- قبل فتح شاشة العملاء: تأكد أن المستخدم يملك الصلاحية من Authority أو UserPermission.


## الشاشات الفارغة الجاهزة (جاهزة للتصميم + كود)
- UsersForm
- CustomersForm
- CasesForm
- EmployeesForm
- CitiesAreasForm
- CourtsForm
- ExpensesForm
- CaseProceduresForm

كل شاشة فيها:
- Action Buttons (New/Save/Delete/Refresh)
- Editor Panel علوي
- Grid سفلي لعرض البيانات

تقدر تفتح أي شاشة من MainForm وتبدأ تضيف كود CRUD مباشرة.


## ملاحظة مهمة
كل شاشة حاليا فيها تصميم شامل للمكونات المطلوبة (حقول + جداول + تبويبات + أزرار) وجاهزة مباشرة لكتابة الكود داخل أحداث الأزرار وربطها بـ SQL.
