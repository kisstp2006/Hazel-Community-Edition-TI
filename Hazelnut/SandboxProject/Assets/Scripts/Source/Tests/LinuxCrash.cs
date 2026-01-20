using System;
using Hazel;

namespace Sandbox.Tests {

    public class LinuxCrashScript : Entity
    {
        private Entity m_CameraEntity;
        private CameraTest m_Camera;

        protected override void OnCreate()
        {
            // This works fine
            m_CameraEntity = FindEntityByTag("Camera");
            Log.Warn($"Found {m_CameraEntity.Tag} ({m_CameraEntity.ID})");

            // This doesn't work on Linux (but works on Windows)
            m_Camera = m_CameraEntity.As<CameraTest>();
        }

        protected override void OnUpdate(float ts)
        {
            m_Camera?.Print();
        }
    }

    public class CameraTest : Entity
    {
        protected override void OnCreate()
        {
        }

        protected override void OnUpdate(float ts)
        {
        }

        public void Print()
        {
            Log.Info("Hi I'm the Camera!");
        }
    }

}