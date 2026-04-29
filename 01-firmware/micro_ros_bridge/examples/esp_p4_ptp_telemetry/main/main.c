#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"

// Micro-ROS headers
#include <uros_network_interfaces.h>
#include <rcl/rcl.h>
#include <rcl/error_handling.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <std_msgs/msg/int32.h>

#ifdef CONFIG_MICRO_ROS_ESP_XRCE_DDS_MIDDLEWARE
#include <rmw_microros/rmw_microros.h>
#endif

#define RCCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){printf("Failed status on line %d: %d.\n",__LINE__,(int)temp_rc); return;}}
#define RCSOFTCHECK(fn) { rcl_ret_t temp_rc = fn; if((temp_rc != RCL_RET_OK)){printf("Failed status on line %d: %d. Continuing...\n",__LINE__,(int)temp_rc);}}

// Global ROS 2 entities
rcl_publisher_t my_publisher;
rcl_subscription_t my_subscriber;
std_msgs__msg__Int32 send_msg;
std_msgs__msg__Int32 recv_msg;

// Callback for subscriber: Called when data arrives on "/esp32/subscriber"
void subscription_callback(const void * msvin)
{
	const std_msgs__msg__Int32 * msg = (const std_msgs__msg__Int32 *)msvin;
	printf("Received from topic: %ld\n", (long)msg->data);
}

// Callback for timer: Periodic execution (e.g. publish telemetry)
void timer_callback(rcl_timer_t * timer, int64_t last_call_time)
{
	(void) last_call_time;
	if (timer != NULL) {
		send_msg.data++; // Increment data
		RCSOFTCHECK(rcl_publish(&my_publisher, &send_msg, NULL));
		printf("Published to topic: %ld\n", (long)send_msg.data);
	}
}

void micro_ros_task(void * arg)
{
	rcl_allocator_t allocator = rcl_get_default_allocator();
	rclc_support_t support;
	rcl_node_t node;
	rcl_timer_t timer;
	rclc_executor_t executor;

	while(1) {
		// 1. Initialize communication options
		rcl_init_options_t init_options = rcl_get_zero_initialized_init_options();
		RCCHECK(rcl_init_options_init(&init_options, allocator));
#ifdef CONFIG_MICRO_ROS_ESP_XRCE_DDS_MIDDLEWARE
		rmw_init_options_t* rmw_options = rcl_init_options_get_rmw_init_options(&init_options);
		rmw_uros_options_set_udp_address(CONFIG_MICRO_ROS_AGENT_IP, CONFIG_MICRO_ROS_AGENT_PORT, rmw_options);
#endif

		// 2. Setup RCLC support
		if (rclc_support_init_with_options(&support, 0, NULL, &init_options, &allocator) != RCL_RET_OK) {
			rcl_ret_t f_ret = rcl_init_options_fini(&init_options); (void)f_ret;
			vTaskDelay(pdMS_TO_TICKS(2000));
			continue;
		}

		// 3. Create Node
		node = rcl_get_zero_initialized_node();
		RCCHECK(rclc_node_init_default(&node, "esp32_robot_node", "", &support));

		// 4. Create Publisher: topic "/esp32/publisher"
		RCCHECK(rclc_publisher_init_default(
			&my_publisher, &node, 
			ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), 
			"/esp32/publisher"));

		// 5. Create Subscriber: topic "/esp32/subscriber"
		RCCHECK(rclc_subscription_init_default(
			&my_subscriber, &node, 
			ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), 
			"/esp32/subscriber"));

		// 6. Create Timer: periodic publish (every 1 second)
		RCCHECK(rclc_timer_init_default2(
			&timer, &support, 
			RCL_MS_TO_NS(1000), 
			timer_callback,
			true));

		// 7. Create Executor to manage timer and subscription
		// Number of handles = 1 (timer) + 1 (subscription) = 2
		RCCHECK(rclc_executor_init(&executor, &support.context, 2, &allocator));
		RCCHECK(rclc_executor_add_timer(&executor, &timer));
		RCCHECK(rclc_executor_add_subscription(&executor, &my_subscriber, &recv_msg, &subscription_callback, ON_NEW_DATA));

		send_msg.data = 0;

		// 8. Main Loop
		while(1){
			rcl_ret_t ret = rclc_executor_spin_some(&executor, RCL_MS_TO_NS(100));
			if (ret != RCL_RET_OK) break; // Error or disconnection
			vTaskDelay(pdMS_TO_TICKS(10));
		}

		// Cleanup on disconnect
		RCCHECK(rcl_publisher_fini(&my_publisher, &node));
		RCCHECK(rcl_subscription_fini(&my_subscriber, &node));
		RCCHECK(rcl_timer_fini(&timer));
		RCCHECK(rcl_node_fini(&node));
		RCCHECK(rclc_support_fini(&support));
		RCCHECK(rcl_init_options_fini(&init_options));
	}
}

void app_main(void)
{
    // Initialize networking (Ethernet/WiFi configured in sdkconfig)
    ESP_ERROR_CHECK(uros_network_interface_initialize());
    
    // Launch micro-ROS task
    xTaskCreate(micro_ros_task, "uros_task", 16384, NULL, 5, NULL);
}
