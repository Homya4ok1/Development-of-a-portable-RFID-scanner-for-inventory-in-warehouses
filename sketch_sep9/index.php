<?php
// ----------------------- 1. НАЛАШТУВАННЯ -----------------------
// Назва файлу для логування.

// ----------------------- 2. ОТРИМАННЯ ТА ОБРОБКА ДАНИХ З ESP32 -----------------------
// Перевіряємо, чи отримано ВСІ необхідні параметри логування.
if (
    !isset($_POST['T_READ']) || 
    !isset($_POST['T_NET_TOTAL']) || 
    !isset($_POST['T_SERVER']) || 
    !isset($_POST['T_ZAGALNYI']) || 
    !isset($_POST['T_MEREZHA'])
) {
    // Якщо метрики відсутні, припускаємо, що це основний запит (login/check)
    // і пропускаємо логування CSV.
    // echo "CSV_LOG_SKIPPED"; // Можна закоментувати
} else {
    // --- 2. ЛОГУВАННЯ У CSV (ТІЛЬКИ ЯКЩО МЕТРИКИ Є) ---
    $logFile = 'metrics_log.csv';

    $T_READ = $_POST['T_READ'];
    $T_NET_TOTAL = $_POST['T_NET_TOTAL'];
    $T_SERVER = $_POST['T_SERVER'];
    $T_ZAGALNYI = $_POST['T_ZAGALNYI'];
    $T_MEREZHA = $_POST['T_MEREZHA'];
    
    // Додаємо Timestamp, який ви видалили
    $data_row = //date('Y-m-d H:i:s') . ';' . 
                $T_READ . ';' . 
                $T_MEREZHA . ';' . 
                $T_NET_TOTAL . ';' . 
                $T_SERVER . ';' .    
                $T_ZAGALNYI . "\n";  

    // ... (Ваша логіка запису заголовків та даних) ...
    if (!file_exists($logFile) || filesize($logFile) == 0) {
        $header = "T_READ_T1;T_NET_CLEAN_T2;T_NET_TOTAL_T5;T_SERVER_T3;T_ZAGALNYI_T4\n"; 
        file_put_contents($logFile, $header, FILE_APPEND);
    }
    file_put_contents($logFile, $data_row, FILE_APPEND);
    
    // Цей скрипт повинен завершитися, якщо це був запит логування!
    finalize_response("LOG_SUCCESS"); 
}
////////////////////////////////////////////////////////////
// ФІКСАЦІЯ T_сервер: Початок обробки PHP
$time_start_server = microtime(true);
// Кодування для ESP32
header('Content-Type: text/plain; charset=utf-8');

// Облікові дані для підключення до MySQL
$servername = "localhost";
$username = "root";
$password = "W2QdjYdKLAa8iBt)";  // додати пароль в файл phpMyAdmin, строка $cfg['Servers'][$i]['password'] = 'ваш пароль)';

$dbname = "rfid_tracking";

// Підключення до бази даних
$mysqli = new mysqli($servername, $username, $password, $dbname);

// Перевірка з'єднання
if ($mysqli->connect_error) {
    die("Помилка підключення: " . $mysqli->connect_error);
}





function finalize_response($response_string) {
    global $time_start_server, $mysqli;
    
    // ФІКСАЦІЯ T_сервер: Завершення обробки PHP
    $time_end_server = microtime(true);
    // Час у мілісекундах, округлений до цілого
    $T_server = round(($time_end_server - $time_start_server) * 1000); 

    // Додавання часу сервера до кінця відповіді
    echo $response_string . "|T_SERVER=" . $T_server . "\n";
    
    // Закриття з'єднання
    $mysqli->close();
    exit;
}

// Отримання даних з POST
$action = $_POST['action'] ?? '';
$uid = $_POST['uid'] ?? '';
$token = $_POST['token'] ?? '';
$resource_table = "resources";
$category_table = "category";
$users_table = "users";

// --- Авторизація користувача (action=login) ---
if ($action === "login") {
    $db = "rfid_tracking";
    $table = "users";
    $column = "uid";
    $userPassword = $_POST['password'] ?? '';

    if (empty($userPassword)) {
       // finalize_response ("INVALID_PASSWORD");
		//finalize_response ("DBT| ");
        //$mysqli->close();
       // exit;
	   finalize_response("INVALID_PASSWORD|DBT|");
    }

    $stmt = $mysqli->prepare("SELECT name, role, password FROM $table WHERE $column=? LIMIT 1");
    if ($stmt) {
        $stmt->bind_param("s", $uid);
        $stmt->execute();
        $stmt->store_result();
        $stmt->bind_result($name, $role, $dbPassword);

        if ($stmt->fetch()) {
            if (!empty($dbPassword) && $userPassword === $dbPassword) {
                $token = bin2hex(random_bytes(16));
                $stmt2 = $mysqli->prepare("UPDATE $table SET token=?, token_timestamp=NOW() WHERE $column=?");
                if ($stmt2) {
                    $stmt2->bind_param("ss", $token, $uid);
                    $stmt2->execute();
                    $response_data = "DB|$db|Table|$table|Column|$column|TOKEN|$token|$name|$role";
                    $stmt2->close();
					finalize_response($response_data); // Викликаємо функцію
                } else {
                    finalize_response ("DB_ERROR_UPDATE");
                }
            } else {
                finalize_response ("INVALID_PASSWORD");
            }
        } else {
            finalize_response ("ACCESS_DENIED");
        }
        $stmt->close();
    } else {
        finalize_response ("DB_ERROR_PREPARE");
    }
}

// --- Перевірка ресурсу (action=check) ---
if ($action === "check") {
    $db = "rfid_tracking";
    $resource_column = "rfid";

    $stmt_auth = $mysqli->prepare("SELECT uid FROM users WHERE token=? AND token_timestamp > (NOW() - INTERVAL 10 MINUTE) LIMIT 1");
    if ($stmt_auth) {
        $stmt_auth->bind_param("s", $token);
        $stmt_auth->execute();
        $stmt_auth->store_result();

        if ($stmt_auth->num_rows === 0) {
            finalize_response ("INVALID_TOKEN_OR_UID");
            $stmt_auth->close();
            exit;
        }
        $stmt_auth->close();
   // Оновлення токена (якщо успішно)
        $stmt_update = $mysqli->prepare("UPDATE users SET token_timestamp=NOW() WHERE token=?");
        if ($stmt_update) {
            $stmt_update->bind_param("s", $token);
            $stmt_update->execute();
            $stmt_update->close();
        }

        $stmt2 = $mysqli->prepare("SELECT r.name, c.name AS category_name, r.qty, r.added_by, r.date FROM $resource_table r INNER JOIN $category_table c ON r.category_id = c.id WHERE r.rfid=? LIMIT 1");
        if ($stmt2) {
            $stmt2->bind_param("s", $uid);
            $stmt2->execute();
            $stmt2->store_result();
            $stmt2->bind_result($name, $category_name, $qty, $added_by, $date);

            if ($stmt2->fetch()) {
                $response_data = "DB|{$db}|Table|{$resource_table}|Column|rfid|RESOURCE|{$name}|{$category_name}|{$qty}|ADDED_BY|{$added_by}|DATE|{$date}";
            } else {
                $response_data = "DB|{$db}|Table|{$resource_table}|Column|rfid|RESOURCE_NOT_FOUND";
            }
            $stmt2->close();
			finalize_response($response_data); // Викликаємо функцію тут
        } else {
            finalize_response ("DB_ERROR_RESOURCE_PREPARE: " . $mysqli->error);
        }
    } else {
        finalize_response ("DB_ERROR_AUTH_PREPARE");
    }
}

// --- Оновлення кількості ресурсу (action=update_quantity) ---
if ($action === "update_quantity") {
    $new_quantity = $_POST['quantity'] ?? '';
    $resource_name = $_POST['name'] ?? '';
    $user_uid = $_POST['user_uid'] ?? '';

    $stmt_auth = $mysqli->prepare("SELECT uid FROM users WHERE token=? AND token_timestamp > (NOW() - INTERVAL 10 MINUTE) LIMIT 1");
    if ($stmt_auth) {
        $stmt_auth->bind_param("s", $token);
        $stmt_auth->execute();
        $stmt_auth->store_result();

        if ($stmt_auth->num_rows === 0) {
            finalize_response ("INVALID_TOKEN_OR_UID");
            $stmt_auth->close();
            exit;
        }
        $stmt_auth->close();

        $added_by_name = '';
        $stmt_get_name = $mysqli->prepare("SELECT name FROM users WHERE uid = ? LIMIT 1");
        if ($stmt_get_name) {
            $stmt_get_name->bind_param("s", $user_uid);
            $stmt_get_name->execute();
            $stmt_get_name->store_result();
            $stmt_get_name->bind_result($added_by_name);
            $stmt_get_name->fetch();
            $stmt_get_name->close();
        }
        $added_by = !empty($added_by_name) ? $added_by_name : $user_uid;

        $stmt_update_qty = $mysqli->prepare("UPDATE $resource_table SET qty=?, added_by=?, user_uid=?, date=NOW() WHERE name=? AND rfid=?");
        if ($stmt_update_qty) {
            $stmt_update_qty->bind_param("issss", $new_quantity, $added_by, $user_uid, $resource_name, $uid);
            $stmt_update_qty->execute();

            if ($mysqli->affected_rows > 0) {
                finalize_response ("QUANTITY_UPDATED");
            } else {
                finalize_response ("UPDATE_FAILED");
            }
            $stmt_update_qty->close();
        } else {
            finalize_response ("DB_ERROR_UPDATE_QTY");
        }
    } else {
        finalize_response ("DB_ERROR_AUTH_PREPARE");
    }
}

// --- Додавання нового ресурсу (action=add_resource) ---
if ($action === "add_resource") {
    $new_name = $_POST['name'] ?? '';
    $new_category_name = $_POST['category'] ?? '';
    $new_quantity = $_POST['quantity'] ?? '';
    $user_uid = $_POST['user_uid'] ?? '';

    $stmt_auth = $mysqli->prepare("SELECT uid FROM users WHERE token=? AND token_timestamp > (NOW() - INTERVAL 10 MINUTE) LIMIT 1");
    if ($stmt_auth) {
        $stmt_auth->bind_param("s", $token);
        $stmt_auth->execute();
        $stmt_auth->store_result();

        if ($stmt_auth->num_rows === 0) {
            finalize_response ("INVALID_TOKEN_OR_UID");
            $stmt_auth->close();
            exit;
        }
        $stmt_auth->close();

        $stmt_update = $mysqli->prepare("UPDATE users SET token_timestamp=NOW() WHERE token=?");
        if ($stmt_update) {
            $stmt_update->bind_param("s", $token);
            $stmt_update->execute();
            $stmt_update->close();
        }

        $added_by_name = '';
        $stmt_get_name = $mysqli->prepare("SELECT name FROM users WHERE uid = ? LIMIT 1");
        if ($stmt_get_name) {
            $stmt_get_name->bind_param("s", $user_uid);
            $stmt_get_name->execute();
            $stmt_get_name->store_result();
            $stmt_get_name->bind_result($added_by_name);
            $stmt_get_name->fetch();
            $stmt_get_name->close();
        }
        $added_by = !empty($added_by_name) ? $added_by_name : $user_uid;

        $category_id = null;
        $stmt_get_category_id = $mysqli->prepare("SELECT id FROM $category_table WHERE name=? LIMIT 1");
        if ($stmt_get_category_id) {
            $stmt_get_category_id->bind_param("s", $new_category_name);
            $stmt_get_category_id->execute();
            $stmt_get_category_id->store_result();
            $stmt_get_category_id->bind_result($category_id);
            $stmt_get_category_id->fetch();
            $stmt_get_category_id->close();
        }

        if ($category_id === null) {
            finalize_response ("CATEGORY_NOT_FOUND");
            $mysqli->close();
            exit;
        }

        $stmt_insert = $mysqli->prepare("INSERT INTO $resource_table (rfid, name, category_id, qty, added_by, user_uid, date) VALUES (?, ?, ?, ?, ?, ?, NOW())");
        if ($stmt_insert) {
            $stmt_insert->bind_param("ssiiss", $uid, $new_name, $category_id, $new_quantity, $added_by, $user_uid);
            if ($stmt_insert->execute()) {
                finalize_response ("RESOURCE_ADDED");
            } else {
                finalize_response ("ADD_FAILED");
            }
            $stmt_insert->close();
        } else {
            finalize_response ("DB_ERROR_INSERT_RESOURCE");
        }
    } else {
        finalize_response ("DB_ERROR_AUTH_PREPARE");
    }
}

// --- Додавання нового користувача (action=add_user) ---
if ($action === "add_user") {
    $name = $_POST['name'] ?? '';
    $password = $_POST['password'] ?? '';
    $user_uid = $_POST['user_uid'] ?? '';
    // Отримання UID нового користувача з POST-запиту
    $new_user_uid = $_POST['uid'] ?? '';

    $stmt_auth = $mysqli->prepare("SELECT role FROM users WHERE uid=? AND token=? AND token_timestamp > (NOW() - INTERVAL 10 MINUTE) LIMIT 1");
    if ($stmt_auth) {
        $stmt_auth->bind_param("ss", $user_uid, $token);
        $stmt_auth->execute();
        $stmt_auth->store_result();
        $stmt_auth->bind_result($role);
        $stmt_auth->fetch();

        if ($stmt_auth->num_rows === 0 || $role !== 'admin') {
            finalize_response ("ACCESS_DENIED_NOT_ADMIN");
            $stmt_auth->close();
            exit;
        }
        $stmt_auth->close();

        $stmt_update = $mysqli->prepare("UPDATE users SET token_timestamp=NOW() WHERE token=?");
        if ($stmt_update) {
            $stmt_update->bind_param("s", $token);
            $stmt_update->execute();
            $stmt_update->close();
        }

        // Вставка нового користувача в базу даних, тепер використовується $new_user_uid
        $stmt_insert = $mysqli->prepare("INSERT INTO users (uid, name, password, role) VALUES (?, ?, ?, 'user')");
        if ($stmt_insert) {
            $stmt_insert->bind_param("sss", $new_user_uid, $name, $password);
            if ($stmt_insert->execute()) {
                finalize_response ("USER_ADDED");
            } else {
                finalize_response ("USER_ADD_ERROR: " . $mysqli->error);
            }
            $stmt_insert->close();
        } else {
            finalize_response ("DB_ERROR_INSERT_USER: " . $mysqli->error);
        }
    } else {
        finalize_response ("DB_ERROR_AUTH_PREPARE");
    }
}
// --- Отримання унікальних категорій (action=get_categories) ---
if ($action === "get_categories") {
    $categories = [];
    $stmt = $mysqli->prepare("SELECT name FROM $category_table ORDER BY name");
    if ($stmt) {
        $stmt->execute();
        $result = $stmt->get_result();
        while ($row = $result->fetch_assoc()) {
            $categories[] = $row['name'];
        }
        $stmt->close();
        finalize_response (implode('|', $categories));
    } else {
        finalize_response ("DB_ERROR_CATEGORY_PREPARE");
    }
}

$mysqli->close();
?>