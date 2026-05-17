project('rgt-notifier', 'cpp', default_options: ['cpp_std=c++20'])

cpp = meson.get_compiler('cpp')

devkit_dep = dependency('rgt-devkit',
  fallback: ['rgt-devkit', 'devkit_dep'],
  required: true,
)

poco_foundation = cpp.find_library('PocoFoundation', required: true)
poco_util = cpp.find_library('PocoUtil', required: true)
poco_net = cpp.find_library('PocoNet', required: true)
poco_netssl = cpp.find_library('PocoNetSSL', required: true)
poco_json = cpp.find_library('PocoJSON', required: true)
poco_crypto = cpp.find_library('PocoCrypto', required: true)
poco_data = cpp.find_library('PocoData', required: false)
poco_data_postgresql = cpp.find_library('PocoDataPostgreSQL', required: false)

poco_redis = cpp.find_library('PocoRedis', required: true)
poco_xml = cpp.find_library('PocoXML', required: true)
poco_jwt = cpp.find_library('PocoJWT', required: true)

sodium = cpp.find_library('sodium', required: true)

rabbitmq = cpp.find_library('rabbitmq', required: true)
simple_amqp = cpp.find_library('SimpleAmqpClient', required: true)

pq = cpp.find_library('pq', required: true)
ssl = cpp.find_library('ssl', required: true)
crypto = cpp.find_library('crypto', required: true)

all_deps = [
  poco_foundation,
  poco_util,
  poco_net,
  poco_netssl,
  poco_json,
  poco_crypto,
  poco_redis,
  poco_xml,
  poco_jwt,
  pq,
  sodium,
  ssl,
  crypto,
  rabbitmq,
  simple_amqp,
  devkit_dep,
]

if poco_data.found()
  all_deps += poco_data
endif

if poco_data_postgresql.found()
  all_deps += poco_data_postgresql
endif

src_files = [
  'src/app/main.cpp',
  'src/platform/NotifierServer.cpp',
  'src/platform/NotifierHandlers.cpp',
  'src/platform/TelegramNotify.cpp',
]

include_dirs = [
  'src/platform',
]

executable('rgt-notifier',
  src_files,
  include_directories: include_dirs,
  dependencies: all_deps,
  link_args: [
    '-Wl,-rpath,@executable_path/../lib',
    '-Wl,-rpath,/opt/homebrew/lib',
    '-Wl,-rpath,/usr/local/lib',
  ],
  cpp_args: ['-DPROJECT_NAME="rgt-notifier"'],
)
