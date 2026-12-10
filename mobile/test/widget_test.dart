import 'package:flutter_test/flutter_test.dart';
import 'package:mobile/main.dart';

void main() {
  testWidgets('ESP32 Mini OS dashboard renders', (WidgetTester tester) async {
    await tester.pumpWidget(const Esp32MiniOsApp());

    // تقدم الإطارات لتجاوز تأخير المحاكاة (350ms) وظهور الشاشة
    await tester.pump(const Duration(milliseconds: 500));
    await tester.pump(const Duration(milliseconds: 500));

    expect(find.text('ESP32 Mini OS'), findsOneWidget);
    expect(find.text('Dashboard'), findsOneWidget);
    expect(find.text('Tasks'), findsOneWidget);
    expect(find.text('System'), findsOneWidget);
  });
}