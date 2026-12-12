enum OsTaskState {
  running,
  ready,
  blocked,
  suspended,
  deleted,
  unknown;

  static OsTaskState fromApiString(String? value) {
    switch (value?.trim().toUpperCase()) {
      case 'RUNNING':
      case 'OS_TASK_RUNNING':
        return OsTaskState.running;
      case 'READY':
      case 'OS_TASK_READY':
        return OsTaskState.ready;
      case 'BLOCKED':
      case 'OS_TASK_BLOCKED':
        return OsTaskState.blocked;
      case 'SUSPENDED':
      case 'OS_TASK_SUSPENDED':
        return OsTaskState.suspended;
      case 'DELETED':
      case 'OS_TASK_DELETED':
        return OsTaskState.deleted;
      default:
        return OsTaskState.unknown;
    }
  }

  String get apiValue => name.toUpperCase();
}

int _parseInt(dynamic value, {int fallback = 0}) {
  if (value is int) return value;
  if (value is num) return value.toInt();
  if (value is String) return int.tryParse(value.trim()) ?? fallback;
  return fallback;
}

class OsTaskInfo {
  final int id;
  final String name;
  final int priority;
  final OsTaskState state;

  const OsTaskInfo({
    required this.id,
    required this.name,
    required this.priority,
    required this.state,
  });

  factory OsTaskInfo.fromJson(Map<String, dynamic> json) {
    final rawState = json['state'] ?? json['task_state'];
    return OsTaskInfo(
      id: _parseInt(json['id'] ?? json['task_id']),
      name: (json['name'] ?? json['task_name'])?.toString() ?? '',
      priority: _parseInt(json['priority'] ?? json['prio']),
      state: OsTaskState.fromApiString(rawState?.toString()),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'id': id,
      'name': name,
      'priority': priority,
      'state': state.apiValue,
    };
  }

  OsTaskInfo copyWith({
    int? id,
    String? name,
    int? priority,
    OsTaskState? state,
  }) {
    return OsTaskInfo(
      id: id ?? this.id,
      name: name ?? this.name,
      priority: priority ?? this.priority,
      state: state ?? this.state,
    );
  }
}

class OsCreateTaskResponse {
  final bool ok;
  final int id;
  final String message;

  const OsCreateTaskResponse({
    required this.ok,
    required this.id,
    required this.message,
  });

  factory OsCreateTaskResponse.fromJson(Map<String, dynamic> json) {
    return OsCreateTaskResponse(
      ok: json['ok'] as bool? ?? true,
      id: _parseInt(json['id'] ?? json['task_id']),
      message: (json['message'] ?? json['msg'])?.toString() ?? 'Task created',
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'id': id,
      'message': message,
    };
  }
}

class OsSystemInfo {
  final bool ok;
  final int uptimeSeconds;
  final int freeHeapBytes;
  final int minimumFreeHeapBytes;
  final int taskCount;

  const OsSystemInfo({
    required this.ok,
    required this.uptimeSeconds,
    required this.freeHeapBytes,
    required this.minimumFreeHeapBytes,
    required this.taskCount,
  });

  factory OsSystemInfo.fromJson(Map<String, dynamic> json) {
    return OsSystemInfo(
      ok: json['ok'] as bool? ?? true,
      uptimeSeconds: _parseInt(json['uptime_seconds'] ?? json['uptime']),
      freeHeapBytes: _parseInt(json['free_heap_bytes'] ?? json['free_heap']),
      minimumFreeHeapBytes: _parseInt(json['minimum_free_heap_bytes'] ?? json['min_free_heap']),
      taskCount: _parseInt(json['task_count'] ?? json['tasks_count']),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'uptime_seconds': uptimeSeconds,
      'free_heap_bytes': freeHeapBytes,
      'minimum_free_heap_bytes': minimumFreeHeapBytes,
      'task_count': taskCount,
    };
  }
}

class OsApiException implements Exception {
  final bool ok;
  final String error;
  final String message;
  final int? statusCode;

  const OsApiException({
    this.ok = false,
    required this.error,
    required this.message,
    this.statusCode,
  });

  factory OsApiException.fromJson(
    Map<String, dynamic> json, {
    int? statusCode,
  }) {
    return OsApiException(
      ok: json['ok'] as bool? ?? false,
      error: (json['error'] ?? json['code'])?.toString() ?? 'INTERNAL_ERROR',
      message: (json['message'] ?? json['msg'] ?? json['detail'])?.toString() ??
          'Unexpected error occurred',
      statusCode: statusCode,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'error': error,
      'message': message,
    };
  }

  @override
  String toString() => '[$error] $message';
}