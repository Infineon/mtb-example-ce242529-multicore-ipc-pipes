/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM0+ in the MultiCore IPC Pipes
*              Application for ModusToolbox.
*
* Related Document: See README.md
*
*
*******************************************************************************
 * (c) 2025-2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
*******************************************************************************/



#include "cy_pdl.h"
#include "cybsp.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* Flag Control */
#define HIGH            (1)
#define LOW             (0)

/* IPC channel number */
#define USED_IPC_CHANNEL        7

/* Release interrupt number. This interrupt is handled by notifier core (CM7) */
#define IPC_RELEASE_INT_NUMBER  6

/* Notify interrupt number. This interrupt is handled by notified core (CM0+) */
#define IPC_NOTIFY_INT_NUMBER   7

/*******************************************************************************
* Function Prototypes
********************************************************************************/
void IpcNotifyInt_ISR(void);

/*******************************************************************************
* Global Variables
********************************************************************************/
static cy_stc_sysint_t stcSysIntIpcNotifyInt =
{
    .intrSrc = ((NvicMux3_IRQn << CY_SYSINT_INTRSRC_MUXIRQ_SHIFT) | (cy_en_intr_t)(cpuss_interrupts_ipc_0_IRQn + USED_IPC_CHANNEL)),
    .intrPriority = 2UL
};


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for the CM0 core.
*
* Parameters:
*  none
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* enable interrupts */
    __enable_irq();

    /* Enable CM7_0. CY_CORTEX_M7_APPL_ADDR is calculated in linker script, check it in case of problems. */
    Cy_SysEnableCM7(CORE_CM7_0, CY_CORTEX_M7_0_APPL_ADDR);

    /* Setup IPC interrupt line */
    Cy_SysInt_Init(&stcSysIntIpcNotifyInt,IpcNotifyInt_ISR);
    /* Enable the interrupt */
    NVIC_EnableIRQ((IRQn_Type) NvicMux3_IRQn);

    /* Don't set the release interrupt. If user needs to use the release interrupt on the client side
     * user must set it after CM0+ server works.
     */
    Cy_IPC_Drv_SetInterruptMask(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER),CY_IPC_NO_NOTIFICATION,(1uL << USED_IPC_CHANNEL));

    /* Initialize LEDs GPIO */
    /* cyhal_gpio_init(CYBSP_USER_LED, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF);*/
    Cy_GPIO_Pin_Init(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, &CYBSP_USER_LED1_config );

    for(;;)
    {
    }
}

/*******************************************************************************
* Function Name: IpcNotifyInt_ISR
********************************************************************************
* Summary:
*  IPC interrupt handler .
*
* Parameters:
*  None
*
* Return:
*  None
*******************************************************************************/
void IpcNotifyInt_ISR(void)
{
    uint32_t u32Led = 0;
    /* Get all the enabled pending interrupts */
    uint32_t intr = Cy_IPC_Drv_GetInterruptStatusMasked(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER));
    uint32_t interruptMasked = Cy_IPC_Drv_ExtractAcquireMask(intr);

    /* Check if the interrupt is caused by the notifier channel */
    if (interruptMasked == (1uL << USED_IPC_CHANNEL))
    {
        /* Clear the interrupt */
        Cy_IPC_Drv_ClearInterrupt(Cy_IPC_Drv_GetIntrBaseAddr(IPC_NOTIFY_INT_NUMBER),CY_IPC_NO_NOTIFICATION,interruptMasked);

        if(CY_IPC_DRV_SUCCESS == Cy_IPC_Drv_ReadMsgWord(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL), &u32Led))
        {
            switch(u32Led)
            {
                case 0:
                    /* cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_ON);*/   /* Led 1 On */
                    Cy_GPIO_Write(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, HIGH);   /* Led 1 On */
                    break;
                case 1:
                    /* cyhal_gpio_write(CYBSP_USER_LED, CYBSP_LED_STATE_OFF);*/  /* Led 1 Off */
                    Cy_GPIO_Write(CYBSP_USER_LED1_PORT, CYBSP_USER_LED1_PIN, LOW);  /* Led 1 Off */
                    break;
                default:
                    break;
            }
        }
        /* Finally release the lock */
        Cy_IPC_Drv_ReleaseNotify(Cy_IPC_Drv_GetIpcBaseAddress(USED_IPC_CHANNEL), (1u << IPC_RELEASE_INT_NUMBER));
    }
}

/* [] END OF FILE */
