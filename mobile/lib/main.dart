import 'package:flutter/material.dart';
import 'screens/os_dashboard_screen.dart';
import 'services/os_api_service.dart';
import 'widgets/os_widgets.dart';

void main() {
  runApp(const Esp32MiniOsApp());
}

class Esp32MiniOsApp extends StatefulWidget {
  const Esp32MiniOsApp({super.key});

  @override
  State<Esp32MiniOsApp> createState() => _Esp32MiniOsAppState();
}

class _Esp32MiniOsAppState extends State<Esp32MiniOsApp> {
  bool _useMock = false;
  String _baseUrl = 'http://192.168.4.1';
  late OsApiService _apiService;

  @override
  void initState() {
    super.initState();
    _apiService = _buildService();
  }

  OsApiService _buildService() {
    return _useMock ? MockOsApiService() : HttpOsApiService(baseUrl: _baseUrl);
  }

  void _handleToggleMock(bool useMock) {
    setState(() {
      _useMock = useMock;
      _apiService = _buildService();
    });
  }

  void _handleUpdateBaseUrl(String newUrl) {
    if (newUrl.isEmpty) return;
    setState(() {
      _baseUrl = newUrl;
      if (!_useMock) {
        _apiService = _buildService();
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'ESP32 Mini OS',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        useMaterial3: true,
        scaffoldBackgroundColor: OsPalette.background,
        colorScheme: const ColorScheme.light(
          primary: OsPalette.primaryBlue,
          onPrimary: OsPalette.surface,
          secondary: OsPalette.darkBlue,
          surface: OsPalette.surface,
          onSurface: OsPalette.textPrimary,
          error: OsPalette.errorRed,
        ),
      ),
      home: OsDashboardScreen(
        apiService: _apiService,
        useMockByDefault: _useMock,
        baseUrl: _baseUrl,
        onToggleConnectionMode: _handleToggleMock,
        onUpdateBaseUrl: _handleUpdateBaseUrl,
      ),
    );
  }
}