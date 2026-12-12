import 'dart:async';
import 'dart:convert';
import 'package:http/http.dart' as http;
import '../models/os_models.dart';

/// الواجهة الموحدة لخدمات ESP32 Mini OS (تدعم المحاكاة والربط الفعلي بنفس العقد البرمجي)
abstract class OsApiService {
  Future<List<OsTaskInfo>> getTasks();
  Future<OsCreateTaskResponse> createTask({
    required String name,
    required int priority,
  });
  Future<void> deleteTask(int id);
  Future<void> suspendTask(int id);
  Future<void> resumeTask(int id);
  Future<void> updateTaskPriority(int id, int priority);
  Future<OsSystemInfo> getSystemInfo();
}

/// خدمة المحاكاة (Mock) للعمل الفوري والاختبار دون الحاجة لهاردوير ESP32
class MockOsApiService implements OsApiService {
  final DateTime _bootTime = DateTime.now().subtract(const Duration(minutes: 14, seconds: 22));
  int _nextId = 5;

  final List<OsTaskInfo> _tasks = [
    const OsTaskInfo(id: 1, name: 'Idle_Task', priority: 0, state: OsTaskState.running),
    const OsTaskInfo(id: 2, name: 'WiFi_Manager', priority: 4, state: OsTaskState.ready),
    const OsTaskInfo(id: 3, name: 'Sensor_Read', priority: 3, state: OsTaskState.blocked),
    const OsTaskInfo(id: 4, name: 'LED_Blink', priority: 2, state: OsTaskState.suspended),
  ];

  Future<void> _simulateLatency() async {
    await Future.delayed(const Duration(milliseconds: 350));
  }

  @override
  Future<List<OsTaskInfo>> getTasks() async {
    await _simulateLatency();
    return List<OsTaskInfo>.from(_tasks);
  }

  @override
  Future<OsCreateTaskResponse> createTask({
    required String name,
    required int priority,
  }) async {
    await _simulateLatency();
    final trimmed = name.trim();
    if (trimmed.isEmpty) {
      throw const OsApiException(
        error: 'INVALID_TASK_NAME',
        message: 'Task name cannot be empty',
        statusCode: 400,
      );
    }
    if (priority < 0 || priority > 10) {
      throw const OsApiException(
        error: 'INVALID_PRIORITY',
        message: 'Priority must be between 0 and 10',
        statusCode: 400,
      );
    }

    final newTask = OsTaskInfo(
      id: _nextId++,
      name: trimmed,
      priority: priority,
      state: OsTaskState.ready,
    );
    _tasks.add(newTask);

    return OsCreateTaskResponse(
      ok: true,
      id: newTask.id,
      message: 'Task created successfully',
    );
  }

  @override
  Future<void> deleteTask(int id) async {
    await _simulateLatency();
    final index = _tasks.indexWhere((t) => t.id == id);
    if (index == -1) {
      throw OsApiException(
        error: 'TASK_NOT_FOUND',
        message: 'Task with id $id was not found',
        statusCode: 404,
      );
    }
    _tasks.removeAt(index);
  }

  @override
  Future<void> suspendTask(int id) async {
    await _simulateLatency();
    final index = _tasks.indexWhere((t) => t.id == id);
    if (index == -1) {
      throw OsApiException(
        error: 'TASK_NOT_FOUND',
        message: 'Task with id $id was not found',
        statusCode: 404,
      );
    }
    _tasks[index] = _tasks[index].copyWith(state: OsTaskState.suspended);
  }

  @override
  Future<void> resumeTask(int id) async {
    await _simulateLatency();
    final index = _tasks.indexWhere((t) => t.id == id);
    if (index == -1) {
      throw OsApiException(
        error: 'TASK_NOT_FOUND',
        message: 'Task with id $id was not found',
        statusCode: 404,
      );
    }
    _tasks[index] = _tasks[index].copyWith(state: OsTaskState.ready);
  }

  @override
  Future<void> updateTaskPriority(int id, int priority) async {
    await _simulateLatency();
    final index = _tasks.indexWhere((t) => t.id == id);
    if (index == -1) {
      throw OsApiException(
        error: 'TASK_NOT_FOUND',
        message: 'Task with id $id was not found',
        statusCode: 404,
      );
    }
    if (priority < 0 || priority > 10) {
      throw const OsApiException(
        error: 'INVALID_PRIORITY',
        message: 'Priority must be between 0 and 10',
        statusCode: 400,
      );
    }
    _tasks[index] = _tasks[index].copyWith(priority: priority);
  }

  @override
  Future<OsSystemInfo> getSystemInfo() async {
    await _simulateLatency();
    final uptime = DateTime.now().difference(_bootTime).inSeconds;
    const totalHeap = 327680;
    final usedByTasks = _tasks.length * 4096;
    final freeHeap = totalHeap - usedByTasks - (uptime % 512);

    return OsSystemInfo(
      ok: true,
      uptimeSeconds: uptime,
      freeHeapBytes: freeHeap,
      minimumFreeHeapBytes: freeHeap - 8192,
      taskCount: _tasks.length,
    );
  }
}

/// خدمة الربط الفعلي مع ESP32 عبر HTTP Wi-Fi (مصدر الحقيقة الوحيد عند تعطيل Mock)
class HttpOsApiService implements OsApiService {
  final String baseUrl;
  final http.Client _client;
  final Duration timeout;

  HttpOsApiService({
    required this.baseUrl,
    http.Client? client,
    this.timeout = const Duration(seconds: 6),
  }) : _client = client ?? http.Client();

  Uri _uri(String path) {
    final cleanBase = baseUrl.endsWith('/') ? baseUrl.substring(0, baseUrl.length - 1) : baseUrl;
    final cleanPath = path.startsWith('/') ? path : '/$path';
    return Uri.parse('$cleanBase$cleanPath');
  }

  Map<String, String> get _headers => const {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
        'Cache-Control': 'no-cache',
      };

  dynamic _decodeResponse(http.Response response) {
    dynamic decoded;
    if (response.body.trim().isNotEmpty) {
      try {
        decoded = jsonDecode(response.body);
      } catch (_) {
        if (response.statusCode >= 200 && response.statusCode < 300) {
          throw OsApiException(
            error: 'INVALID_JSON',
            message: 'Invalid JSON response from ESP32: ${response.body}',
            statusCode: response.statusCode,
          );
        }
        throw OsApiException(
          error: 'HTTP_${response.statusCode}',
          message: response.body.trim(),
          statusCode: response.statusCode,
        );
      }
    }

    if (response.statusCode >= 200 && response.statusCode < 300) {
      if (decoded is Map<String, dynamic> && decoded['ok'] == false) {
        throw OsApiException.fromJson(decoded, statusCode: response.statusCode);
      }
      return decoded ?? <String, dynamic>{};
    }

    if (decoded is Map<String, dynamic>) {
      throw OsApiException.fromJson(decoded, statusCode: response.statusCode);
    }

    throw OsApiException(
      error: 'HTTP_${response.statusCode}',
      message: 'Request failed with status ${response.statusCode}',
      statusCode: response.statusCode,
    );
  }

  @override
  Future<List<OsTaskInfo>> getTasks() async {
    final res = await _client.get(_uri('/api/tasks'), headers: _headers).timeout(timeout);
    final data = _decodeResponse(res);

    List<dynamic> rawList;
    if (data is List<dynamic>) {
      rawList = data;
    } else if (data is Map<String, dynamic>) {
      final candidate = data['tasks'] ?? data['data'];
      if (candidate is! List<dynamic>) {
        throw OsApiException(
          error: 'INVALID_TASKS_PAYLOAD',
          message: 'Expected a task list in /api/tasks response',
          statusCode: res.statusCode,
        );
      }
      rawList = candidate;
    } else {
      throw OsApiException(
        error: 'INVALID_TASKS_PAYLOAD',
        message: 'Unexpected response format from /api/tasks',
        statusCode: res.statusCode,
      );
    }

    return rawList
        .map((e) => OsTaskInfo.fromJson(Map<String, dynamic>.from(e as Map)))
        .toList();
  }

  @override
  Future<OsCreateTaskResponse> createTask({
    required String name,
    required int priority,
  }) async {
    final res = await _client
        .post(
          _uri('/api/tasks'),
          headers: _headers,
          body: jsonEncode({'name': name, 'priority': priority}),
        )
        .timeout(timeout);
    final data = _decodeResponse(res);
    if (data is Map<String, dynamic>) {
      return OsCreateTaskResponse.fromJson(data);
    }
    return const OsCreateTaskResponse(ok: true, id: 0, message: 'Task created');
  }

  @override
  Future<void> deleteTask(int id) async {
    final res = await _client.delete(_uri('/api/tasks/$id'), headers: _headers).timeout(timeout);
    _decodeResponse(res);
  }

  @override
  Future<void> suspendTask(int id) async {
    final res = await _client.post(_uri('/api/tasks/$id/suspend'), headers: _headers).timeout(timeout);
    _decodeResponse(res);
  }

  @override
  Future<void> resumeTask(int id) async {
    final res = await _client.post(_uri('/api/tasks/$id/resume'), headers: _headers).timeout(timeout);
    _decodeResponse(res);
  }

  @override
  Future<void> updateTaskPriority(int id, int priority) async {
    final res = await _client
        .put(
          _uri('/api/tasks/$id/priority'),
          headers: _headers,
          body: jsonEncode({'priority': priority}),
        )
        .timeout(timeout);
    _decodeResponse(res);
  }

  @override
  Future<OsSystemInfo> getSystemInfo() async {
    final res = await _client.get(_uri('/api/system'), headers: _headers).timeout(timeout);
    final data = _decodeResponse(res);
    if (data is! Map<String, dynamic>) {
      throw OsApiException(
        error: 'INVALID_SYSTEM_PAYLOAD',
        message: 'Unexpected response format from /api/system',
        statusCode: res.statusCode,
      );
    }
    return OsSystemInfo.fromJson(data);
  }
}